/* The soft-float compares, ==, !=, <, <=, > and >= on doubles and floats,
   on every pair of signed zeros, subnormals, normal numbers, the largest
   ones, infinities and NaNs, against an order computed on the bits.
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

/* gcc calls them only through the operators below; programs may call
   them directly.  1 if unordered.  */
extern int __cmpdf2 (double, double);
extern int __cmpsf2 (float, float);

static int
sign (int v)
{
  return (v > 0) - (v < 0);
}

#define CHECK(a, b, o)							\
  do									\
    if ((a == b) != (o == 0) || (a != b) != (o != 0)			\
	|| (a < b) != (o == -1) || (a <= b) != (o == -1 || o == 0)	\
	|| (a > b) != (o == 1) || (a >= b) != (o == 1 || o == 0))	\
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

int
main (void)
{
  for (unsigned i = 0; i < sizeof (dv) / sizeof (dv[0]); i++)
    for (unsigned j = 0; j < sizeof (dv) / sizeof (dv[0]); j++)
      {
	union { double d; u32 l[2]; } x, y;
	volatile double a, b;
	int o = order_d (dv[i][0], dv[i][1], dv[j][0], dv[j][1]);

	x.l[0] = dv[i][0];
	x.l[1] = dv[i][1];
	y.l[0] = dv[j][0];
	y.l[1] = dv[j][1];
	a = x.d;
	b = y.d;
	CHECK (a, b, o);
	if (sign (__cmpdf2 (a, b)) != (o == 2 ? 1 : o))
	  abort ();
      }
  for (unsigned i = 0; i < sizeof (fv) / sizeof (fv[0]); i++)
    for (unsigned j = 0; j < sizeof (fv) / sizeof (fv[0]); j++)
      {
	union { float f; u32 l; } x, y;
	volatile float a, b;
	int o = order_f (fv[i], fv[j]);

	x.l = fv[i];
	y.l = fv[j];
	a = x.f;
	b = y.f;
	CHECK (a, b, o);
	if (sign (__cmpsf2 (a, b)) != (o == 2 ? 1 : o))
	  abort ();
      }
  return 0;
}
