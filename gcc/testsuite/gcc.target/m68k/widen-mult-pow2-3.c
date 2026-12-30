/* The truncation of a widening multiplication narrows what is before it: a
   mask becomes the extension of a byte, and the exclusive or of two bytes
   needs one extension and not two.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -m68020" } */

unsigned long
crc (const unsigned long *t, const unsigned char *p, unsigned long c, long n)
{
  while (n--)
    c = t[(c ^ *p++) & 255] ^ (c >> 8);
  return c;
}

unsigned short
crc16 (const unsigned short *t, const unsigned char *p, unsigned short c,
       long n)
{
  while (n--)
    c = (c << 8) ^ t[(c >> 8) ^ *p++];
  return c;
}

/* { dg-final { scan-assembler-times {and\.l #255,} 2 } } */
/* { dg-final { scan-assembler-times {eor\.b} 1 } } */
/* { dg-final { scan-assembler-not {and\.l #65535,} } } */
/* { dg-final { scan-assembler-not {not\.b} } } */
