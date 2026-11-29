/* { dg-do compile } */
/* { dg-options "-O2 -m68020 -m68881 -mbranch-layout=emu68" } */

/* The translator takes FBcc for taken when it goes backward, at any
   distance: a long loop that ends with FBcc stays as it is.  */

extern volatile int v[32];

#define STORE4(I) v[I] = n; v[I + 1] = n; v[I + 2] = n; v[I + 3] = n

double
fp_loop (double x, double limit, int n)
{
  do
    {
      STORE4 (0);
      STORE4 (4);
      STORE4 (8);
      STORE4 (12);
      STORE4 (16);
      STORE4 (20);
      STORE4 (24);
      STORE4 (28);
      x = x * 0.5;
    }
  while (x > limit);
  return x;
}

/* { dg-final { scan-assembler {\tfjn?[a-z]+ } } } */
/* { dg-final { scan-assembler-not {\tjra} } } */
