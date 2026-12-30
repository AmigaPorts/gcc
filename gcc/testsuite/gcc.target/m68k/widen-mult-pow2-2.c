/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -m68000" } */

/* The truncation of a widening multiplication replaces the mask.  */

unsigned short
masked (const unsigned short *t, unsigned long x)
{
  x = x * 5 + 1;
  return t[x & 0xffff] ^ x;
}

/* The high word of Y is zero, and only the extension tells.  */

unsigned long long
two_words (unsigned long long y)
{
  if (y > 0xffffffffULL)
    __builtin_unreachable ();
  return y * 32;
}

/* { dg-final { scan-assembler-not {and\.l #65535|swap} } } */
/* { dg-final { scan-assembler-times {lsl\.l #5} 1 } } */
