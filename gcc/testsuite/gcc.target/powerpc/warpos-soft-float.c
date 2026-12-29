/* { dg-do compile { target powerpc-*-warpos* } } */
/* { dg-options "-msoft-float" } */
/* { dg-error "WarpOS requires the hardware floating-point ABI" "" { target *-*-* } 0 } */

double
divide (double x, double y)
{
  return x / y;
}
