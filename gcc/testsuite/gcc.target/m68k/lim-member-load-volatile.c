/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer -fdump-tree-lim2-details" } */
/* { dg-additional-options "--param=lim-speculative-member-loads=1" { target { ! *-*-amigaos* } } } */

/* An interrupt, a signal or another task can store DATA and then READY, so
   DATA must not be loaded before READY.  */

struct state
{
  int data;
  int count;
  volatile int ready;
};

extern volatile int ready;

int
member (struct state *a, int n)
{
  int sum = 0;
  do
    if (a->ready)
      sum += a->data;
  while (--n);
  return sum;
}

int
global (struct state *b, int n)
{
  int sum = 0;
  do
    {
      b->count++;
      if (ready)
	sum += b->data;
    }
  while (--n);
  return sum;
}

int
volatile_asm (struct state *c, int n)
{
  int sum = 0;
  do
    {
      int r;
      c->count++;
      asm volatile ("moveq #0,%0" : "=d" (r));
      if (r)
	sum += c->data;
    }
  while (--n);
  return sum;
}

/* The load is always executed here, but still only after the flag.  */

int
wait (struct state *e, int n)
{
  int sum = 0;
  do
    {
      while (!e->ready)
	;
      sum += e->data;
    }
  while (--n);
  return sum;
}

/* The load must not leave the inner loop either: PRE would then move it out of
   the outer one.  */

int
nested (struct state *d, int *p, int n, int m)
{
  int sum = 0;
  do
    {
      int i = m;
      while (!ready)
	;
      do
	{
	  d->count++;
	  if (*p++)
	    sum += d->data;
	}
      while (--i);
    }
  while (--n);
  return sum;
}

/* The same with the flag in front of the loop.  */

int
before (struct state *f, int *p, int x, int n)
{
  int sum = 0;
  if (x)
    sum = f->data;
  while (!ready)
    ;
  do
    {
      f->count++;
      if (*p++)
	sum += f->data;
    }
  while (--n);
  return sum;
}

/* Nothing is volatile here, although GCC marks the end of ARR so.  */

int
local_array (struct state *g, int *p, int n)
{
  int sum = 0;
  do
    {
      int arr[4];
      g->count++;
      if (*p++)
	sum += g->data;
      arr[*p & 3] = n;
      arr[p[1] & 3] = 2;
      sum += arr[p[2] & 3];
    }
  while (--n);
  return sum;
}

/* { dg-final { scan-tree-dump-not "Moving statement \[^\n\]*\[a-f\]_\[0-9\]+\\(D\\)->data" "lim2" } } */
/* { dg-final { scan-tree-dump-times "Moving statement \[^\n\]*g_\[0-9\]+\\(D\\)->data;\n\[^\n\]*out of loop" 1 "lim2" } } */
