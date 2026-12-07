/* At -Os from the 68020 on, muls.l and divs.l by a constant are 6 bytes
   with the constant.  A multiplication by 7 is a shift and a subtraction
   of the same size, and a signed division by 16 is the sign test, an
   addition and asr, a few bytes more: both several times as fast up to
   the 68040.  */
/* { dg-do compile } */
/* { dg-options "-m68030 -Os" } */

int
m7 (int e)
{
  return e * 7;
}

int
d16 (int e)
{
  return e / 16;
}

int
m7d16 (int e)
{
  return e * 7 / 16;
}

/* { dg-final { scan-assembler-not "muls\\.l" } } */
/* { dg-final { scan-assembler-not "divs\\.l" } } */
/* { dg-final { scan-assembler-times "asr\\.l #4" 2 } } */
