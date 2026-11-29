/* { dg-do compile } */
/* { dg-options "-O2 -mbranch-layout=emu68 -mbranch-layout-probability=50 -mbranch-layout-range=0" } */

/* With a probability of 50% a branch with an even estimate is likely in
   both directions.  It changes once; the compiler must not invert it
   again and again.  */

extern void h (int);

void
even (int a)
{
  if (a & 1)
    h (1);
  else
    h (2);
}

/* { dg-final { scan-assembler-times {\tjra \.?L[0-9]+\n} 1 } } */
