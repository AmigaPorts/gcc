/* These keep the widening multiplication.  An index that comes from a PHI: T +
   K is computed once, and the loop has one scaled address.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -m68020" } */

unsigned long
column (const unsigned char t[][4], const unsigned short *next, unsigned long i,
	unsigned long k)
{
  unsigned long s = 0;
  for (i &= 0xffff; i; i = next[i])
    s += t[i][k];
  return s;
}

/* A second variable index.  */

unsigned long
row (const unsigned short t[][4], unsigned long x, unsigned short mask)
{
  return t[x & mask][x & 1];
}

/* A computed value: 16 bits of the multiplication are enough.  */

unsigned long
scaled (const unsigned short *t, unsigned short k, unsigned short mask)
{
  return t[(k * 5) & mask];
}

/* The same behind a conversion that does not extend.  */

unsigned long
converted (const unsigned short *t, unsigned short k, unsigned short mask)
{
  return t[(unsigned long) (k * 5L) & mask];
}

/* { dg-final { scan-assembler-times {move\.b \(%?a[0-6],%?d[0-7]\.l\*4\)} 1 } } */
/* { dg-final { scan-assembler-times {move\.w \(%?a[0-6],%?d[0-7]\.l\*8\)} 1 } } */
/* { dg-final { scan-assembler-not {lea \(%?a[0-6],%?d[0-7]\.l\*} } } */
/* { dg-final { scan-assembler-not {mulu\.w} } } */
