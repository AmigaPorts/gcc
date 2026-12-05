/* On the 68000, a long and with a constant whose high word is all ones is
   an and.w: (d >> 1) & -4 in place of three shifts (asr.l #2, lsr.l #1,
   lsl.l #2), the byte offset of the middle element of a long array
   (AmigaPorts/m68k-amigaos-gcc#471).  */
/* { dg-do compile } */
/* { dg-options "-O2 -m68000" } */

unsigned long
f (long d)
{
  return ((unsigned long) (d >> 2) >> 1) << 2;
}

/* { dg-final { scan-assembler "and\\.w" } } */
/* { dg-final { scan-assembler-not "lsl\\.l" } } */
/* { dg-final { scan-assembler-not "lsr\\.l" } } */
