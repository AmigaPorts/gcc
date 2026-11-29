/* { dg-do compile } */
/* { dg-options "-O2 -mbranch-layout=emu68" } */

/* A backward branch that is unlikely taken and that is not in a loop
   stays as it is: outside loops the estimate is not reliable enough.  */

extern int g (void);

int
retry (void)
{
  int x;
  do
    x = g ();
  while (__builtin_expect (x == 0, 0));
  return x;
}

/* { dg-final { scan-assembler {\tjeq} } } */
/* { dg-final { scan-assembler-not {\tjra} } } */
