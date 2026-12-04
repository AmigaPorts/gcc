/* The 68000 has no 32-bit divide, and at -Os a division by a constant is
   a library call.  The quotient and the remainder by the same constant are
   then one call to the divmod libfunc, not two.  frac_carry writes the
   remainder as a subtraction, which folds to a modulo.  */
/* { dg-do compile } */
/* { dg-options "-m68000 -Os -ffreestanding" } */

typedef unsigned long ULONG;

ULONG q, r;
long sq, sr;

void
millis (ULONG num)
{
  q = num / 1000;
  r = num % 1000;
}

void
smillis (long num)
{
  sq = num / 1000;
  sr = num % 1000;
}

ULONG
frac_carry (ULONG *frac)
{
  ULONG carry = *frac / 50;
  *frac -= carry * 50;
  return carry;
}

/* { dg-final { scan-assembler-times "__amigaos_udivmodsi4" 2 } } */
/* { dg-final { scan-assembler-times "__amigaos_divmodsi4" 1 } } */
/* { dg-final { scan-assembler-not "__u?divsi3" } } */
/* { dg-final { scan-assembler-not "__u?modsi3" } } */
