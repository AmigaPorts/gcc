/* Zero extensions from memory and in place, with the flags of the result.  */
/* { dg-do run } */
/* { dg-options "-O2 -fomit-frame-pointer" } */

#define NOIPA __attribute__ ((noipa))

NOIPA unsigned long
chase (const unsigned short *p, unsigned long i, long n)
{
  while (n--)
    i = p[i];
  return i;
}

NOIPA unsigned long
chaseb (const unsigned char *p, unsigned long i, long n)
{
  while (n--)
    i = p[i];
  return i;
}

NOIPA unsigned long
sum (const unsigned short *p, const unsigned char *q, long n)
{
  unsigned long s = 0;
  while (n--)
    s += (unsigned long) *p++ * 65537ul + *q++;
  return s;
}

NOIPA unsigned long
sumdown (const unsigned short *p, const unsigned char *q, long n)
{
  unsigned long s = 0;
  while (n--)
    s = s * 3 + *--p + *--q;
  return s;
}

NOIPA unsigned long
vol (volatile unsigned short *p, volatile unsigned char *q)
{
  unsigned long a = *p, b = *q;
  return a << 16 | b;
}

NOIPA unsigned long
in_place (unsigned long x)
{
  return (x >> 3) & 0xffff;
}

NOIPA unsigned long
flags (unsigned long x, unsigned long y, unsigned long *r)
{
  x = (x ^ y) & 0xffff;
  *r = x;
  return x ? 1 : 2;
}

NOIPA long
sign (unsigned long x, unsigned long y, long *r)
{
  long z = (x ^ y) & 0xffff;
  *r = z;
  return z > 0 ? 3 : z < 0 ? 4 : 5;
}

int
main (void)
{
  static const unsigned short p[] = { 3, 0, 1, 0xffff, 2 };
  static const unsigned char q[] = { 4, 2, 0, 1, 3, 0xff };
  unsigned short v = 0x8001;
  unsigned char w = 0x80;
  unsigned long r;
  long s;

  if (chase (p, 4, 1) != 2 || chase (p, 4, 4) != 3 || chase (p, 4, 5) != 0xffff)
    __builtin_abort ();
  if (chaseb (q, 0, 3) != 1 || chaseb (q, 5, 1) != 0xff)
    __builtin_abort ();
  if (sum (p, q, 5) != 0x00060005ul + 10)
    __builtin_abort ();
  if (sumdown (p + 5, q + 5, 5)
      != ((((5ul * 3 + 0x10000) * 3 + 1) * 3 + 2) * 3 + 7))
    __builtin_abort ();
  if (vol (&v, &w) != 0x80010080)
    __builtin_abort ();
  if (in_place (0xffffffff) != 0xffff || in_place (0xfff80007) != 0)
    __builtin_abort ();
  if (flags (0x12340000, 0, &r) != 2 || r != 0
      || flags (0x12348000, 0xffff0000, &r) != 1 || r != 0x8000)
    __builtin_abort ();
  if (sign (0xffff0000, 0, &s) != 5 || s != 0
      || sign (0xffff8000, 0, &s) != 3 || s != 0x8000)
    __builtin_abort ();
  return 0;
}
