/* With -mfp-ret-also-in-d0, a function compiled for an FPU returns a float
   in d0 and a double in d0/d1 as well as in fp0, for callers that read them
   there.  A long double stays in fp0 only, a call reads only fp0, and a
   function whose callee returns only in fp0 can't end in a sibling call.  */
/* { dg-do compile } */
/* { dg-options "-O2 -m68020 -m68881 -mfp-ret-also-in-d0" } */

extern double g (double);

double twice (double x) { return x * 2.0; }
float half (float x) { return x * 0.5f; }
double tail (double x) { return g (x); }
double use (double x) { return g (x) + 1.0; }
long double ld (long double x) { return x * 2; }

/* twice, tail and use copy a double to d0/d1, half a float to d0.  */
/* { dg-final { scan-assembler-times "move\\.l \\(sp\\)\\+,d1" 3 } } */
/* { dg-final { scan-assembler-times "fmove\\.s fp0,d0" 1 } } */
/* { dg-final { scan-assembler-not "jra\[ \t\]+_g" } } */
