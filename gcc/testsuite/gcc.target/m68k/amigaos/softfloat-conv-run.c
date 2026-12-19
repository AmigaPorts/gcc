/* { dg-do run } */
/* { dg-additional-options "-msoft-float" } */
/* libgcc's conversions between 32-bit integers, floats and doubles: the
   results of arguments that take each path through them.  */

#include "preserved-regs.h"

/* Converting X, a FROM, gives EXPECTED, a TO: the same bits.  */
#define CHECK(TO, FROM, X, EXPECTED) \
  do { \
    static volatile FROM x = (X); \
    TO result = (TO) x, expected = (EXPECTED); \
    if (__builtin_memcmp (&result, &expected, sizeof result)) \
      __builtin_abort (); \
  } while (0)

/* The same, with the result that the compiler calculates.  */
#define SAME(TO, FROM, X) CHECK (TO, FROM, X, (TO) (X))

#define CHECK_NAN(TO, FROM, X) \
  do { \
    static volatile FROM x = (X); \
    TO result = (TO) x; \
    if (!__builtin_isnan (result)) \
      __builtin_abort (); \
  } while (0)

#define INF __builtin_inf ()
#define INFF __builtin_inff ()

static void
from_integers (void)
{
  /* The first bit in each position that the normalization tests.  */
  static const long values[] = {
    0, 1, 2, 5, 0xc, 0x1b, 0xff, 0x100, 0x7fff, 0x10000, 0x123456,
    0xffffff, 0x1000000, 0x8000000, 0x10000000, 0x3fffffff, 0x40000000,
    0x12345678, 0x7fffffff
  };

  for (unsigned i = 0; i < sizeof values / sizeof values[0]; i++)
    {
      volatile long x = values[i];
      volatile unsigned long u = values[i];
      /* Exact in a double, so twice the half is the number again.  */
      volatile double half = x / 2.;

      if (x != (long) (double) x || u != (unsigned long) (double) u
	  || -x != (long) (double) -x || half + half != (double) x
	  || (double) u != (double) x)
	__builtin_abort ();
    }

  SAME (double, long, -0x7fffffff - 1);
  SAME (double, unsigned long, 0x80000000);
  SAME (double, unsigned long, 0xffffffff);

  SAME (float, long, 0);
  SAME (float, long, -7);
  SAME (float, long, 0xffffff);
  SAME (float, long, 0x1000001);		/* ties to even */
  SAME (float, long, 0x1000003);
  SAME (float, long, -0x1000005);
  SAME (float, long, 0x12345678);
  SAME (float, long, 0x7fffffbf);
  SAME (float, long, 0x7fffffc0);		/* rounds up to 2^31 */
  SAME (float, long, -0x7fffffff - 1);
  SAME (float, unsigned long, 0);
  SAME (float, unsigned long, 0x80000080);
  SAME (float, unsigned long, 0xffffff7f);
  SAME (float, unsigned long, 0xffffff80);	/* rounds up to 2^32 */
}

static void
to_integers (void)
{
  SAME (long, double, 0.);
  SAME (long, double, -0.);
  SAME (long, double, 0.99);
  SAME (long, double, -1.99);
  SAME (long, double, 0x1p-1060);
  SAME (long, double, 1048576.5);
  SAME (long, double, -2097151.75);
  SAME (long, double, 2097152.5);		/* with bits of the low long */
  SAME (long, double, -123456789.9);
  SAME (long, double, 2147483647.5);
  SAME (long, double, -2147483648.);
  CHECK (long, double, 2147483648., 0x7fffffff);
  CHECK (long, double, -2147483649., -0x7fffffff - 1);
  CHECK (long, double, 1e30, 0x7fffffff);
  CHECK (long, double, -INF, -0x7fffffff - 1);
  CHECK (long, double, __builtin_nan (""), 0x7fffffff);

  SAME (unsigned long, double, 0.5);
  SAME (unsigned long, double, 2147483647.5);
  SAME (unsigned long, double, 2147483648.);
  SAME (unsigned long, double, 3000000000.75);
  SAME (unsigned long, double, 4294967295.5);
  CHECK (unsigned long, double, 4294967296., 0xffffffff);
  CHECK (unsigned long, double, INF, 0xffffffff);
  CHECK (unsigned long, double, -1., 0xffffffff);

  SAME (long, float, 0.f);
  SAME (long, float, 0.99f);
  SAME (long, float, -7.5f);
  SAME (long, float, 8388607.5f);
  SAME (long, float, 16777215.f);
  SAME (long, float, -16777216.f);
  SAME (long, float, 0x1.fffffep30f);
  SAME (long, float, -0x1p31f);
  CHECK (long, float, 0x1p31f, 0x7fffffff);
  CHECK (long, float, -0x1.000002p31f, -0x7fffffff - 1);
  CHECK (long, float, INFF, 0x7fffffff);

  SAME (unsigned long, float, 0x1p31f);
  SAME (unsigned long, float, 0x1.fffffep31f);
  CHECK (unsigned long, float, 0x1p32f, 0xffffffff);
  CHECK (unsigned long, float, -2.f, 0xfffffffe);
}

static void
between_floats (void)
{
  SAME (double, float, 0.f);
  SAME (double, float, -0.f);
  SAME (double, float, 1.5f);
  SAME (double, float, -0x1.fffffep127f);
  SAME (double, float, 0x1p-126f);
  SAME (double, float, 0x1p-149f);		/* subnormal */
  SAME (double, float, -0x1.fffffcp-127f);
  SAME (double, float, INFF);
  CHECK_NAN (double, float, __builtin_nanf (""));

  SAME (float, double, 0.);
  SAME (float, double, -0.);
  SAME (float, double, 1.5);
  SAME (float, double, 0x1.0000010000000p0);	/* ties to even */
  SAME (float, double, 0x1.0000030000000p0);
  SAME (float, double, -0x1.0000010000001p0);
  SAME (float, double, 0x1.fffffefffffffp127);
  CHECK (float, double, 0x1.ffffffp127, INFF);	/* rounds up to infinity */
  CHECK (float, double, -1e300, -INFF);
  SAME (float, double, 0x1p-126);
  SAME (float, double, 0x1.fffffffffffffp-127);	/* up to the smallest normal */
  SAME (float, double, 0x1.23456789abcdep-130);	/* subnormal */
  SAME (float, double, 0x1p-149);
  SAME (float, double, 0x1.8p-149);		/* ties to even */
  SAME (float, double, 0x1.8000000000001p-149);
  SAME (float, double, 0x1p-150);
  SAME (float, double, -0x1.0000000000001p-150);
  SAME (float, double, 0x1p-160);
  SAME (float, double, 0x1p-1060);
  SAME (float, double, INF);
  CHECK_NAN (float, double, __builtin_nan (""));
}

/* The functions change only d0, d1, a0 and a1.  */
#define HELPER(NAME, SYMBOL) \
  extern void NAME (void) __asm ("\"" SYMBOL "\"")
HELPER (floatsisf, "@__floatsisf");
HELPER (floatunsisf, "@__floatunsisf");
HELPER (floatsidf, "@__floatsidf");
HELPER (floatunsidf, "@__floatunsidf");
HELPER (fixsfsi, "_d0@__fixsfsi");
HELPER (fixunssfsi, "_d0@__fixunssfsi");
HELPER (fixdfsi, "_d0@__fixdfsi");
HELPER (fixunsdfsi, "_d0@__fixunsdfsi");
HELPER (extendsfdf2, "_d0@__extendsfdf2");
HELPER (truncdfsf2, "_d0@__truncdfsf2");

int
main (void)
{
  from_integers ();
  to_integers ();
  between_floats ();

  check_preserved (floatsisf, 0x12345678, 0, 0, 0);
  check_preserved (floatunsisf, 0x12345678, 0, 0, 0);
  check_preserved (floatsidf, 0x12345678, 0, 0, 0);
  check_preserved (floatunsidf, 0x12345678, 0, 0, 0);
  check_preserved (fixsfsi, 0x40e00000, 0, 0, 0);
  check_preserved (fixunssfsi, 0x40e00000, 0, 0, 0);
  /* 123456789.9 takes the low long, and saves a register for that.  */
  check_preserved (fixdfsi, 0x419d6f34, 0x57999999, 0, 0);
  check_preserved (fixunsdfsi, 0x419d6f34, 0x57999999, 0, 0);
  check_preserved (extendsfdf2, 0x40e00000, 0, 0, 0);
  /* A subnormal result, which saves registers too.  */
  check_preserved (truncdfsf2, 0x37d23456, 0x789abcde, 0, 0);
  return 0;
}
