/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer -fdump-tree-lim2-details" } */
/* { dg-additional-options "--param=lim-speculative-member-loads=1" { target { ! *-*-amigaos* } } } */

struct state
{
  int first;
  int second;
};

extern void release (struct state *);

/* RELEASE may free *S.  The access before it says nothing about the inner
   loop behind it, so the load must not move in front of that.  */

int
freed (struct state *s, int *p, int n, int m)
{
  int sum = 0;
  do
    {
      sum += s->first;
      release (s);
      int i = m;
      do
	if (*p++)
	  sum += s->second;
      while (--i);
    }
  while (--n);
  return sum;
}

/* The same with the access in another inner loop.  */

int
freed_sibling (struct state *t, int *p, int n, int m)
{
  int sum = 0;
  do
    {
      int i = 4;
      do
	{
	  t->first += i;
	  sum += *p++;
	}
      while (--i);
      release (t);
      i = m;
      do
	if (*p++)
	  sum += t->second;
      while (--i);
    }
  while (--n);
  return sum;
}

/* Here each iteration of the inner loop accesses *U, and it follows the
   call.  */

int
accessed (struct state *u, int *p, int n, int m)
{
  int sum = 0;
  do
    {
      release (0);
      int i = m;
      do
	{
	  u->first++;
	  if (*p++)
	    sum += u->second;
	}
      while (--i);
    }
  while (--n);
  return sum;
}

/* { dg-final { scan-tree-dump-not "Moving statement \[^\n\]*s_\[0-9\]+\\(D\\)->second" "lim2" } } */
/* { dg-final { scan-tree-dump-not "Moving statement \[^\n\]*t_\[0-9\]+\\(D\\)->second" "lim2" } } */
/* { dg-final { scan-tree-dump "Moving statement \[^\n\]*u_\[0-9\]+\\(D\\)->second" "lim2" } } */
