/* ixemul's sincos takes other arguments, and it has no cexp: the sin and
   cos of the same argument stay two calls.  It has no float functions.
   amigaos.exp runs this file with -mcrt=ixemul in place of the board's
   runtime.  */
/* { dg-do link } */
/* { dg-options "-O2 -save-temps" } */

__attribute__ ((noinline)) double
d (double x)
{
  return __builtin_sin (x) * __builtin_cos (x);
}

volatile double xd = 0.5;

int
main (void)
{
  return d (xd) > 1.0;
}

/* { dg-final { scan-assembler-not "cexp" } } */
/* { dg-final { scan-assembler-not "sincos" } } */
/* { dg-final { scan-assembler-times {\m_sin\M} 1 } } */
/* { dg-final { scan-assembler-times {\m_cos\M} 1 } } */
