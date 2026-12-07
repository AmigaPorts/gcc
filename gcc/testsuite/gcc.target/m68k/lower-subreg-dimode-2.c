/* x >> 32 is the high word of x and a zero, so the xor takes one eor.l.  It
   fails because of the 68000's costs: a register move costs so much that
   lower-subreg leaves a shift by 32 whole.  */
/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer" } */

unsigned long long
fold (unsigned long long x)
{
  return x ^ x >> 32;
}

/* { dg-final { scan-assembler-times "eor\\.l" 1 { xfail *-*-* } } } */
/* { dg-final { scan-assembler-not "moveq #0" { xfail *-*-* } } } */
