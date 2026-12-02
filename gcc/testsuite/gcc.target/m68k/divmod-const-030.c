/* On the 68020 and 68030, muls.l with a 64-bit result is about half as
   slow as divs.l, so a remainder by a constant uses the reciprocal.  The
   high part of the 64-bit product must not cost as much as a 64-bit
   shift of a 64-bit multiply.  */
/* { dg-do compile } */
/* { dg-options "-O2 -m68030" } */
/* { dg-final { scan-assembler "muls\\.l" } } */
/* { dg-final { scan-assembler-not "divsl" } } */

int
r (int x)
{
  return x % 40;
}
