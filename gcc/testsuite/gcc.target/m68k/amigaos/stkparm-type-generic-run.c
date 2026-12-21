/* A C library's prototype for double, with an explicit calling convention,
   doesn't change __builtin_isinf and __builtin_isnan, which take any
   floating-point type: converted to double, a large long double becomes
   infinite.  */
/* { dg-do run } */
/* { dg-options "-O2" } */

__attribute__ ((stkparm)) int isinf (double);
__attribute__ ((stkparm)) int isnan (double);

__attribute__ ((noipa)) int
check_isinf (long double x)
{
  return __builtin_isinf (x);
}

__attribute__ ((noipa)) int
check_isnan (long double x)
{
  return __builtin_isnan (x);
}

int
main (void)
{
  if (check_isinf (1e4000L) || !check_isinf (__builtin_infl ()))
    __builtin_abort ();
  if (check_isnan (1e4000L) || !check_isnan (__builtin_nanl ("")))
    __builtin_abort ();
  return 0;
}
