/* { dg-do compile } */
/* { dg-options "-O2 -mbranch-layout=emu68" } */

/* A backward branch that is unlikely taken and that is in a loop goes
   forward to a jump after the function.  */

extern int g (void);

void
retry (int *p, int n)
{
  do
    {
      int x;
      do
	x = g ();
      while (__builtin_expect (x == 0, 0));
      *p++ = x;
    }
  while (--n);
}

/* { dg-final { scan-assembler {\tjeq (\.?L[0-9]+)\n(.*\n)*\trts\n\1:\n\tjra \.?L[0-9]+\n} } } */
