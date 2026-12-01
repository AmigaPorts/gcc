/* The soft-float arithmetic, conversions and compares, wherever the
   program gets them from: the arithmetic from the C library, the compares
   from libgcc's lb1amigaos.S, and the conversions from libgcc's fpgnulib.c
   unless the C library has its own.  Infinities, NaNs, signed zeros and
   subnormals included.  */

/* { dg-do run } */
/* { dg-skip-if "the 68000 has no -fbaserel32, the 6888x does it inline" { *-*-* } { "-fbaserel32" "-resident32" "-m68881" "-mhard-float" } { "" } } */
/* { dg-options "-m68000 -O2" } */

extern void abort (void);

typedef unsigned long u32;
typedef unsigned long long u64;

union d { double d; u64 u; };
union f { float f; u32 u; };

static u64
dbits (double x)
{
  union d v = { x };
  return v.u;
}

static u32
fbits (float x)
{
  union f v = { x };
  return v.u;
}

static double
dfrom (u64 u)
{
  union d v;
  v.u = u;
  return v.d;
}

static float
ffrom (u32 u)
{
  union f v;
  v.u = u;
  return v.f;
}

volatile double d1 = 1.0, d3 = 3.0, dnorm = 0x1p-1022, dbig = 0x1p1023;
volatile float f1 = 1.0f, f3 = 3.0f, fnorm = 0x1p-126f, fbig = 0x1p127f;
volatile double dzero = 0.0;
volatile float fzero = 0.0f;
volatile long l7 = -7;
volatile unsigned long ubig = 0xfffffff0ul;

#define CHECK(x) do { if (!(x)) abort (); } while (0)

int
main (void)
{
  double dinf = dbig * 4, dnan = dinf - dinf, dsub = dnorm / 4;
  float finf = fbig * 4, fnan = finf - finf, fsub = fnorm / 4;

  /* Rounding to nearest, ties to even.  */
  CHECK (dbits (d1 / d3) == 0x3fd5555555555555ull);
  CHECK (fbits (f1 / f3) == 0x3eaaaaab);
  CHECK (dbits (d1 + 0x1p-53) == dbits (1.0));
  CHECK (dbits (d1 + 0x1.8p-53) == 0x3ff0000000000001ull);

  /* Infinities, NaN, subnormals and the signed zero.  */
  CHECK (dbits (dinf) == 0x7ff0000000000000ull);
  CHECK (fbits (finf) == 0x7f800000);
  CHECK (dbits (dsub) == 0x0004000000000000ull);
  CHECK (fbits (fsub) == 0x00200000);
  CHECK (dbits (-dzero) == 0x8000000000000000ull);
  CHECK (fbits (-fzero) == 0x80000000);
  CHECK (dbits (d1 / -dinf) == 0x8000000000000000ull);

  /* Compares: a NaN is unordered, the two zeros are equal.  */
  CHECK (!(dnan == dnan) && dnan != dnan);
  CHECK (!(dnan < d1) && !(dnan <= d1) && !(dnan > d1) && !(dnan >= d1));
  CHECK (!(fnan < f1) && !(fnan <= f1) && !(fnan > f1) && !(fnan >= f1));
  CHECK (dzero == -dzero && fzero == -fzero);
  CHECK (-d3 < -d1 && -d1 < dzero && dsub > dzero && dinf > dbig);
  CHECK (-f3 < -f1 && -f1 < fzero && fsub > fzero && finf > fbig);

  /* Conversions, also of an infinity, a subnormal and -0.  */
  CHECK (dbits ((double) finf) == 0x7ff0000000000000ull);
  CHECK (fbits ((float) dinf) == 0x7f800000);
  CHECK (fbits ((float) dfrom (0x8000000000000000ull)) == 0x80000000);
  CHECK (dbits ((double) ffrom (0x00000001)) == 0x36a0000000000000ull);
  CHECK (fbits ((float) dsub) == 0);
  CHECK ((long) (d3 * l7) == -21 && (float) l7 == -7.0f);
  CHECK ((unsigned long) (double) ubig == ubig);
  return 0;
}
