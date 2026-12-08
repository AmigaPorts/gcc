/* On the 68000 a rotate of a long by 9 to 15 or 17 to 23 is swap and a
   rotate by at most 7, and a shift left of a word or a byte by 1 is an
   addition.  */
/* { dg-do compile } */
/* { dg-options "-m68000 -O2 -fomit-frame-pointer" } */

unsigned long
rol12 (unsigned long x)
{
  return (x << 12) | (x >> 20);
}

unsigned long
rol20 (unsigned long x)
{
  return (x << 20) | (x >> 12);
}

unsigned short
shlw (unsigned short x)
{
  return x << 1;
}

unsigned char
shlb (unsigned char x)
{
  return x << 1;
}

/* { dg-final { scan-assembler-times "swap" 2 } } */
/* { dg-final { scan-assembler "ror\\.l #4" } } */
/* { dg-final { scan-assembler "rol\\.l #4" } } */
/* { dg-final { scan-assembler-not "moveq #12" } } */
/* { dg-final { scan-assembler "add\\.w d0,d0" } } */
/* { dg-final { scan-assembler "add\\.b d0,d0" } } */
/* { dg-final { scan-assembler-not "lsl\\.\[wb\] #1" } } */
