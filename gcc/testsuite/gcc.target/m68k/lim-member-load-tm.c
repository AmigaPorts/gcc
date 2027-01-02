/* { dg-do compile } */
/* { dg-require-effective-target fgnu_tm } */
/* { dg-options "-O2 -m68000 -fgnu-tm -fomit-frame-pointer -fdump-tree-lim2-details" } */
/* { dg-additional-options "--param=lim-speculative-member-loads=1" { target { ! *-*-amigaos* } } } */

/* In a transaction the load must stay behind its condition: another thread
   may store S->step while that is false.  It only moves in the second copy of
   the loop, which has no instrumentation and runs without other
   transactions, or as one of the hardware.  */

struct state
{
  int step;
  int sum;
};

void
add_steps (struct state *s, int *p, int n)
{
  __transaction_atomic
    {
      do
	{
	  s->sum++;
	  if (*p++)
	    s->sum += s->step;
	}
      while (--n);
    }
}

/* { dg-final { scan-tree-dump-times "Moving statement \[^\n\]*s_\[0-9\]+\\(D\\)->step" 1 "lim2" } } */
