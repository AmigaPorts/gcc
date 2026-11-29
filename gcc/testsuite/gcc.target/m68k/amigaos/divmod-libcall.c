/* On the 68000, a / b and a % b of the same operands are one call that
   returns both, signed or unsigned.  From the 68020 on, divsl.l and
   divul.l give both.

   A constant divisor makes no call: the divmod transform leaves it to a
   multiply by the reciprocal, four mulu.w on the 68000, and the remainder
   reuses the quotient.  */

/* { dg-do compile } */
/* { dg-skip-if "the 68000 has no -fbaserel32" { *-*-* } { "-fbaserel32" "-resident32" } { "" } } */
/* { dg-options "-m68000 -O2" } */

unsigned long
udivmod (unsigned long a, unsigned long b, unsigned long *r)
{
  *r = a % b;
  return a / b;
}

long
sdivmod (long a, long b, long *r)
{
  *r = a % b;
  return a / b;
}

unsigned long
udivmod10 (unsigned long a, unsigned long *r)
{
  *r = a % 10;
  return a / 10;
}

/* { dg-final { scan-assembler-times "___amigaos_udivmodsi4" 1 } } */
/* { dg-final { scan-assembler-times "___amigaos_divmodsi4" 1 } } */
/* { dg-final { scan-assembler-not "___u?divsi3|___u?modsi3" } } */
/* { dg-final { scan-assembler-times "mulu\\.w" 4 } } */
