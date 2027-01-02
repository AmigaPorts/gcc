/* { dg-do compile } */
/* { dg-options "-O2 -g" } */

/* Several variables depend on a conversion of the incremented P.  This was an
   internal compiler error with checking enabled: the debug temporary for the
   conversion was in front of the increment.  */

extern int stop (void);

void
store (unsigned p, int n, int k)
{
  do
    {
      unsigned next = p + 4;
      int *q = (int *) next;
      q[1] = n;
      *(int *) p = k;
      int *r = q + 1;
      int *s = q + 2;
      int *t = q;
      if (stop ())
	return;
      p = next;
    }
  while (--n);
}
