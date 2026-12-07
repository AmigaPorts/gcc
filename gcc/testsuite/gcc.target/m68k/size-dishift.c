/* At -Os a logical shift of a 64-bit value by 32 or more is split into its
   32-bit parts, as at -O2: the one-insn form is a shift, a move and a
   clear, and it keeps its operand in two registers where one word is
   used.  The first parameter of mix is read as one word, 20(sp).  */
/* { dg-do compile } */
/* { dg-options "-m68000 -Os -fomit-frame-pointer" } */

typedef unsigned long long u64;

u64
mix (u64 hi, u64 lo)
{
  return (hi << 60) | (lo >> 4);
}

/* { dg-final { scan-assembler-times "lsl\\.l" 2 } } */
/* { dg-final { scan-assembler-not "moveq #0," } } */
/* { dg-final { scan-assembler-not "clr\\.l" } } */
