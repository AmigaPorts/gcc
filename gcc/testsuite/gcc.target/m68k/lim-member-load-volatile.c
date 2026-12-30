/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer -fdump-tree-lim2-details" } */

/* An interrupt, a signal or another task can store DATA and then READY, so
   DATA must not be loaded before READY.  */

struct state
{
  int count;
  volatile int ready;
  int data;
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

/* Here the load can leave the inner loop, but not the outer one.  */

int
nested (struct state *d, int *p, int n, int m)
{
  int sum = 0;
  do
    if (ready)
      {
	int i = m;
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

/* { dg-final { scan-tree-dump-not "Moving statement \[^\n\]*\[abce\]_\[0-9\]+\\(D\\)->data" "lim2" } } */
/* { dg-final { scan-tree-dump-times "Moving statement \[^\n\]*d_\[0-9\]+\\(D\\)->data;\n\[^\n\]*out of loop" 1 "lim2" } } */
