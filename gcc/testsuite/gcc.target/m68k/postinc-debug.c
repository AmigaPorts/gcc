/* { dg-do compile } */
/* { dg-options "-Og -g -fdump-tree-autoinc-details" } */

/* The load of X moves to the addition.  OLD has the value of X behind the
   store, so it must not become *P there.  */

void g (int);

void
sink_load (int *p, int k, int n)
{
  do
    {
      int x = *p;
      k = k * 3 + n;
      *p = x + k;
      int old = x;
      g (k);
      p++;
    }
  while (--n);
}

/* The increment of Q moves in front of the way out, and Q is still the
   incremented variable behind it.  */

int
move_increment (int *q, int n)
{
  int sum = 0;
  do
    {
      sum += *q;
      g (sum);
      if (sum == n)
	break;
      q++;
      g (n);
    }
  while (--n);
  return sum;
}

/* { dg-final { scan-tree-dump "Moving the load to its modification: x_" "autoinc" } } */
/* { dg-final { scan-tree-dump "Placing q_" "autoinc" } } */
/* { dg-final { scan-tree-dump "DEBUG old => x_\[0-9\]+\n" "autoinc" } } */
/* { dg-final { scan-tree-dump-not "DEBUG old => \[^x\]" "autoinc" } } */
/* { dg-final { scan-tree-dump-not "DEBUG q => q_\[0-9\]+ \\+" "autoinc" } } */
