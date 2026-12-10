/* With -ffast-math, the sin and cos of the same argument are one fsincos, not
   a call to sincos or cexp.  */
/* { dg-do compile } */
/* { dg-skip-if "ixemul has neither sincos nor cexp, so gcc keeps the two calls" { m68k-*-amigaos* } { "-mcrt=ixemul" } { "" } } */
/* { dg-options "-O2 -m68020 -m68881 -ffast-math" } */

double
both (double x)
{
  return __builtin_sin (x) * __builtin_cos (x);
}

float
bothf (float x)
{
  return __builtin_sinf (x) * __builtin_cosf (x);
}

long double
bothl (long double x)
{
  return __builtin_sinl (x) * __builtin_cosl (x);
}

/* { dg-final { scan-assembler-times "fsincos" 3 } } */
/* { dg-final { scan-assembler-not "fsin\[.\]" } } */
/* { dg-final { scan-assembler-not "fcos" } } */
/* { dg-final { scan-assembler-not "jsr|jbsr|bsr" } } */
