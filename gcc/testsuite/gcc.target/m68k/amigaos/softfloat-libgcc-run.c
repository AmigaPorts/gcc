/* libgcc's own soft-float arithmetic, lb1sf68.S: -lgcc comes before the C
   library, whose arithmetic would win otherwise.  An infinity times a NaN
   is a NaN in both orders, a finite number over zero is an infinity also
   when the low word of its mantissa is not zero, negation flips the sign
   bit only, of zeros and NaNs too, and a float quotient that falls exactly
   halfway rounds to even.  */

/* { dg-do run } */
/* { dg-skip-if "the 68000 has no -fbaserel32, the 6888x does it inline" { *-*-* } { "-fbaserel32" "-resident32" "-m68881" "-mhard-float" } { "" } } */
/* { dg-options "-m68000 -O2 -lgcc" } */

extern void abort (void);

typedef unsigned long u32;
typedef unsigned long long u64;

extern double __negdf2 (double);
extern float __negsf2 (float);

static u64
dbits (double x)
{
  union { double d; u64 u; } v = { x };
  return v.u;
}

static double
dfrom (u64 u)
{
  union { double d; u64 u; } v;
  v.u = u;
  return v.d;
}

static u32
fbits (float x)
{
  union { float f; u32 u; } v = { x };
  return v.u;
}

static float
ffrom (u32 u)
{
  union { float f; u32 u; } v;
  v.u = u;
  return v.f;
}

static int
isnan_bits (u64 u)
{
  return (u & 0x7fffffffffffffffull) > 0x7ff0000000000000ull;
}

volatile double inf_d, nan_d, nanlo_d, ulp1_d, zero_d;
volatile float tiny_f, big_f;

int
main (void)
{
  inf_d = dfrom (0x7ff0000000000000ull);
  nan_d = dfrom (0x7ff8000000000000ull);
  nanlo_d = dfrom (0x7ff0000000000001ull);
  ulp1_d = dfrom (0x3ff0000000000001ull);
  zero_d = 0.0;
  tiny_f = ffrom (0x00800000);
  big_f = ffrom (0x4b800000);

  if (!isnan_bits (dbits (inf_d * nan_d)) || !isnan_bits (dbits (nan_d * inf_d))
      || !isnan_bits (dbits (inf_d * nanlo_d))
      || !isnan_bits (dbits (nanlo_d * inf_d)))
    abort ();
  if (dbits (ulp1_d / zero_d) != 0x7ff0000000000000ull)
    abort ();
  if (dbits (__negdf2 (0.0)) != 0x8000000000000000ull
      || dbits (__negdf2 (dfrom (0x8000000000000000ull))) != 0
      || dbits (__negdf2 (dfrom (0x7ff8000000001234ull)))
	 != 0xfff8000000001234ull)
    abort ();
  if (fbits (__negsf2 (0.0f)) != 0x80000000
      || fbits (__negsf2 (ffrom (0x7fc01234))) != 0xffc01234)
    abort ();
  /* 2^-126 / 2^24 is half the smallest subnormal: +0.  */
  if (fbits (tiny_f / big_f) != 0)
    abort ();
  return 0;
}
