/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -m68000" } */

/* The mask makes I * 2 a widening multiplication, which must not truncate and
   extend I again.  */

unsigned short
load (const unsigned short *p, unsigned long i, unsigned short mask)
{
  return p[i & mask];
}

/* A real extension is still there.  */

unsigned long
twice (unsigned short a)
{
  return (unsigned long) a * 2;
}

/* Two small values still make a widening multiplication.  */

unsigned long
times (unsigned long i, unsigned long j)
{
  if (i > 65535 || j > 65535)
    __builtin_unreachable ();
  return (unsigned long) i * j;
}

/* And so does a constant that is not a power of two.  */

unsigned long
other (unsigned long i)
{
  if (i > 65535)
    __builtin_unreachable ();
  return i * 40961;
}

/* { dg-final { scan-assembler-times {moveq #0} 3 } } */
/* { dg-final { scan-assembler-not {and\.l #65535} } } */
/* { dg-final { scan-assembler-times {mulu\.w} 1 } } */
