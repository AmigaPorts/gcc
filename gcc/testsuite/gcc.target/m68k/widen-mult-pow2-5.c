/* The product is not the only variable in the address: T + K stays before the
   loop, and K is not loaded in it.  */
/* { dg-do compile } */
/* { dg-options "-Os -fomit-frame-pointer -m68000" } */

unsigned long
sum (const unsigned char *t, const unsigned long *q, unsigned short mask,
     unsigned long k, long n)
{
  unsigned long s = 0;
  while (n--)
    s += t[(*q++ & mask) * 4 + k];
  return s;
}

/* { dg-final { scan-assembler-not {%?d3} } } */
