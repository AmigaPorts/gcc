/* The soft-float compares, ==, !=, <, <=, > and >= and isunordered () on
   doubles and floats, on every pair of signed zeros, subnormals, normal
   numbers, the largest ones, infinities and NaNs, and on random pairs that
   differ in a few bits.  The expected order is computed from the bits.
   -lgcc comes before the C library, so the compares are libgcc's.  */

/* { dg-do run } */
/* { dg-skip-if "the 68000 has no -fbaserel32, the 6888x does it inline" { *-*-* } { "-fbaserel32" "-resident32" "-m68881" "-mhard-float" } { "" } } */
/* { dg-options "-m68000 -O2 -lgcc" } */

extern void abort (void);

typedef unsigned long u32;

/* -1, 0 or 1 as x is less, equal or greater, and 2 if unordered.  */

static int
order_d (u32 xh, u32 xl, u32 yh, u32 yl)
{
  u32 ax = xh & 0x7fffffff, ay = yh & 0x7fffffff;
  long long kx, ky;

  if (ax > 0x7ff00000 || (ax == 0x7ff00000 && xl != 0)
      || ay > 0x7ff00000 || (ay == 0x7ff00000 && yl != 0))
    return 2;
  kx = (long long) ((unsigned long long) ax << 32 | xl);
  ky = (long long) ((unsigned long long) ay << 32 | yl);
  if (xh & 0x80000000)
    kx = -kx;
  if (yh & 0x80000000)
    ky = -ky;
  return kx < ky ? -1 : kx > ky;
}

static int
order_f (u32 x, u32 y)
{
  long kx = x & 0x7fffffff, ky = y & 0x7fffffff;

  if (kx > 0x7f800000 || ky > 0x7f800000)
    return 2;
  if (x & 0x80000000)
    kx = -kx;
  if (y & 0x80000000)
    ky = -ky;
  return kx < ky ? -1 : kx > ky;
}

#define CHECK(a, b, o)							\
  do									\
    if ((a == b) != (o == 0) || (a != b) != (o != 0)			\
	|| (a < b) != (o == -1) || (a <= b) != (o == -1 || o == 0)	\
	|| (a > b) != (o == 1) || (a >= b) != (o == 1 || o == 0)	\
	|| !__builtin_isunordered (a, b) != (o != 2))			\
      abort ();								\
  while (0)

static const u32 dv[][2] = {
  { 0, 0 }, { 0x80000000, 0 }, { 0, 1 }, { 0x80000000, 1 },
  { 0x000fffff, 0xffffffff }, { 0x00100000, 0 }, { 0x3ff00000, 0 },
  { 0x3ff00000, 1 }, { 0xbff00000, 0 }, { 0xbff00000, 1 },
  { 0x3fefffff, 0xffffffff }, { 0x7fefffff, 0xffffffff },
  { 0xffefffff, 0xffffffff }, { 0x7ff00000, 0 }, { 0xfff00000, 0 },
  { 0x7ff00000, 1 }, { 0x7ff80000, 0 }, { 0xfff00000, 1 },
  { 0xffffffff, 0xffffffff }, { 0x40000000, 0x80000000 },
  { 0xc0000000, 0x80000000 }, { 0x3ff00000, 0x80000000 },
  { 0xbff00000, 0x80000000 }
};

static const u32 fv[] = {
  0, 0x80000000, 1, 0x80000001, 0x007fffff, 0x00800000, 0x3f800000,
  0x3f800001, 0xbf800000, 0xbf800001, 0x7f7fffff, 0xff7fffff, 0x7f800000,
  0xff800000, 0x7f800001, 0x7fc00000, 0xffffffff, 0x40000000, 0xc0000000
};

static void
check_d (u32 xh, u32 xl, u32 yh, u32 yl)
{
  union { double d; u32 l[2]; } x = { .l = { xh, xl } }, y = { .l = { yh, yl } };
  volatile double a = x.d, b = y.d;
  int o = order_d (xh, xl, yh, yl);

  CHECK (a, b, o);
}

static void
check_f (u32 xl, u32 yl)
{
  union { float f; u32 l; } x = { .l = xl }, y = { .l = yl };
  volatile float a = x.f, b = y.f;
  int o = order_f (xl, yl);

  CHECK (a, b, o);
}

static u32
next_random (void)
{
  static u32 x = 0x12345678;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  return x;
}

int
main (void)
{
  for (unsigned i = 0; i < sizeof (dv) / sizeof (dv[0]); i++)
    for (unsigned j = 0; j < sizeof (dv) / sizeof (dv[0]); j++)
      check_d (dv[i][0], dv[i][1], dv[j][0], dv[j][1]);
  for (unsigned i = 0; i < sizeof (fv) / sizeof (fv[0]); i++)
    for (unsigned j = 0; j < sizeof (fv) / sizeof (fv[0]); j++)
      check_f (fv[i], fv[j]);

  for (int i = 0; i < 3000; i++)
    {
      u32 h = next_random (), l = next_random (), bits = next_random ();

      /* Make some of them infinities, NaNs and zeros.  */
      if ((bits & 15) == 0)
	h |= 0x7ff00000;
      else if ((bits & 15) == 1)
	h &= 0x80000000;
      if ((bits & 0x70) == 0)
	l = 0;
      u32 h2 = bits & 0x100 ? h : h ^ (bits & 0x80000003);
      u32 l2 = bits & 0x200 ? l : bits & 0x400 ? l ^ 0x80000000 : ~l;
      check_d (h, l, h2, l2);
      check_d (h2, l2, h, l);
      check_f (h, h2);
      check_f (h2, h);
    }
  return 0;
}
