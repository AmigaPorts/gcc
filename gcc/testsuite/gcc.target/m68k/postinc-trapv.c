/* { dg-do compile } */
/* { dg-options "-O2 -ftrapv -fdump-tree-autoinc-details" } */

/* The increment of I can trap, so it must not move in front of the way out
   of the loop.  */

extern int stop (void);

int
sum (int i)
{
  int s = 0;
  for (;;)
    {
      s ^= *(int *) i;
      if (stop ())
	return s;
      i = i + 4;
    }
}

/* { dg-final { scan-tree-dump-not "Placing" "autoinc" } } */
