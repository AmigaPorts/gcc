/* { dg-do compile } */
/* { dg-options "-O2 -mbranch-layout=emu68" } */

/* The translator takes a short backward branch for taken: a short loop
   stays as it is.  */

extern volatile int v;

void
short_loop (int *p)
{
  int x;
  do
    {
      x = *p++;
      v = x;
    }
  while (x != 0);
}

/* { dg-final { scan-assembler {\tjne} } } */
/* { dg-final { scan-assembler-not {\tjra} } } */
