/* { dg-do compile } */
/* { dg-options "-O2 -m68040 -mhard-float -fsignaling-nans -fomit-frame-pointer -fdump-tree-lim2-details" } */
/* { dg-additional-options "--param=lim-speculative-member-loads=1" { target { ! *-*-amigaos* } } } */

/* Loading S->value into an FP register raises an exception if it is a
   signaling NaN, so the load must stay behind its condition.  That of
   S->step can move.  */

struct state
{
  double value;
  int step;
  int count;
};

double
add_values (struct state *s, int *p, int n)
{
  double sum = 0;
  do
    {
      s->count++;
      if (*p++)
	{
	  sum += s->value;
	  s->count += s->step;
	}
    }
  while (--n);
  return sum;
}

/* { dg-final { scan-tree-dump-not "Moving statement \[^\n\]*s_\[0-9\]+\\(D\\)->value" "lim2" } } */
/* { dg-final { scan-tree-dump "Moving statement \[^\n\]*s_\[0-9\]+\\(D\\)->step" "lim2" } } */
