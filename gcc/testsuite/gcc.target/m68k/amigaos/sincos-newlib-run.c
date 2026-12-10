/* With newlib, the sin and cos of the same argument are one call to sincos,
   not cexp, which computes an exponential too.  newlib has no sincosl.
   amigaos.exp runs this file with -mcrt=newlib in place of the board's
   runtime.  */
/* { dg-do run } */
/* { dg-options "-O2 -save-temps" } */

__attribute__ ((noinline)) float
f (float x)
{
  return __builtin_sinf (x) * __builtin_cosf (x);
}

__attribute__ ((noinline)) double
d (double x)
{
  return __builtin_sin (x) * __builtin_cos (x);
}

__attribute__ ((noinline)) long double
l (long double x)
{
  return __builtin_sinl (x) * __builtin_cosl (x);
}

volatile float xf = 0.5f;
volatile double xd = 0.5;
volatile long double xl = 0.5L;

int
main (void)
{
  /* sin (0.5) * cos (0.5) is sin (1) / 2.  */
  const double want = 0.42073549240394825;

  if (__builtin_fabs (f (xf) - want) > 1e-6
      || __builtin_fabs (d (xd) - want) > 1e-15
      || __builtin_fabsl (l (xl) - want) > 1e-15)
    __builtin_abort ();
  return 0;
}

/* { dg-final { scan-assembler-not "cexp" } } */
/* { dg-final { scan-assembler-times {\m_sincosf\M} 1 } } */
/* { dg-final { scan-assembler-times {\m_sincos\M} 1 } } */
/* { dg-final { scan-assembler-not {\m_sincosl\M} } } */
/* { dg-final { scan-assembler-times {\m_sinl\M} 1 } } */
/* { dg-final { scan-assembler-times {\m_cosl\M} 1 } } */
