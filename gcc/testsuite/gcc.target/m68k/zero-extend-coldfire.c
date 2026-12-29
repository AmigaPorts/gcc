/* ColdFire extends with one and.l, also when tuned for a 68000.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -mcpu=5206 -mtune=68000" } */

unsigned
load (const unsigned short *p, unsigned i)
{
  do
    i = p[i];
  while (i > 7);
  return i;
}

unsigned
loadb (const unsigned char *p, unsigned i)
{
  do
    i = p[i];
  while (i > 7);
  return i;
}

unsigned
in_place (unsigned x, unsigned y)
{
  return ((x ^ y) + y) & 0xffff;
}

/* { dg-final { scan-assembler-times {and\.l #65535,} 2 } } */
/* { dg-final { scan-assembler-times {and\.l #255,} 1 } } */
/* { dg-final { scan-assembler-not {swap} } } */
