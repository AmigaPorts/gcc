/* The 68060 extends with one and.l.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -m68060" } */

unsigned long
load (const unsigned short *p, unsigned long i)
{
  do
    i = p[i];
  while (i > 7);
  return i;
}

unsigned long
loadb (const unsigned char *p, unsigned long i)
{
  do
    i = p[i];
  while (i > 7);
  return i;
}

unsigned long
in_place (unsigned long x, unsigned long y)
{
  return ((x ^ y) + y) & 0xffff;
}

/* { dg-final { scan-assembler-times {and\.l #65535,} 2 } } */
/* { dg-final { scan-assembler-times {and\.l #255,} 1 } } */
/* { dg-final { scan-assembler-not {swap} } } */
