/* With the board's runtime, libnix or clib2, the sin and cos of the same
   argument are one call to sincos, for every type.  newlib and ixemul are
   tested by sincos-newlib-run.c and sincos-ixemul-link.c.  */
/* { dg-do compile } */
/* { dg-options "-O2" } */
/* { dg-skip-if "tested apart" { *-*-* } { "-mcrt=newlib" "-mcrt=ixemul" } { "" } } */

float f (float x) { return __builtin_sinf (x) * __builtin_cosf (x); }
double d (double x) { return __builtin_sin (x) * __builtin_cos (x); }
long double l (long double x) { return __builtin_sinl (x) * __builtin_cosl (x); }

/* { dg-final { scan-assembler-not "cexp" } } */
/* { dg-final { scan-assembler-times {\m_sincosf\M} 1 } } */
/* { dg-final { scan-assembler-times {\m_sincos\M} 1 } } */
/* { dg-final { scan-assembler-times {\m_sincosl\M} 1 } } */
