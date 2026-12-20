/* { dg-do run } */
/* { dg-additional-options "-msoft-float" } */
/* libgcc's conversions between long long, floats and doubles: the results of
   arguments that take each path through them.  */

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

#define INF __builtin_inf ()
#define INFF __builtin_inff ()

typedef long long ll;
typedef unsigned long long ull;

#define LL_MAX 0x7fffffffffffffffLL
#define LL_MIN (-LL_MAX - 1)
#define ULL_MAX 0xffffffffffffffffULL

static void
from_integers (void)
{
  /* A number of up to 31 bits, with its first bit in each position.  It is
     exact in a double, and in a float if it has only that bit.  */
  for (int i = 0; i < 63; i++)
    {
      volatile ll bit = 1LL << i;
      volatile ll x = bit | 1LL << (i > 30 ? i - 30 : 0);
      volatile ull u = x;

      if (x != (ll) (double) x || -x != (ll) (double) -x
	  || u != (ull) (double) u || (double) u != (double) x
	  || bit != (ll) (float) bit || -bit != (ll) (float) -bit
	  || (float) (ull) bit != (float) bit)
	__builtin_abort ();
    }

  SAME (double, ll, 0);
  SAME (double, ll, -1);
  SAME (double, ll, 0xffffffffLL);
  SAME (double, ll, -0xffffffffLL);
  SAME (double, ll, 0x100000000LL);
  SAME (double, ll, 0x1fffffffffffffLL);	/* 53 bits */
  SAME (double, ll, 0x20000000000001LL);	/* ties to even */
  SAME (double, ll, 0x20000000000003LL);
  SAME (double, ll, -0x20000000000005LL);
  SAME (double, ll, 0x123456789abcdef0LL);
  SAME (double, ll, 0x7ffffffffffffdffLL);
  SAME (double, ll, LL_MAX);			/* rounds up to 2^63 */
  SAME (double, ll, LL_MIN);
  SAME (double, ull, 0);
  SAME (double, ull, 0xffffffffULL);
  SAME (double, ull, 0x8000000000000000ULL);
  SAME (double, ull, 0x8000000000000400ULL);
  SAME (double, ull, 0xfffffffffffffbffULL);
  SAME (double, ull, ULL_MAX);			/* rounds up to 2^64 */

  SAME (float, ll, 0);
  SAME (float, ll, -7);
  SAME (float, ll, 0xffffffffLL);
  SAME (float, ll, -0xffffff80LL);
  SAME (float, ll, 0x1000001LL << 32);		/* ties to even */
  SAME (float, ll, 0x1000003LL << 32);
  SAME (float, ll, (0x1000001LL << 32) + 1);	/* more than a tie */
  SAME (float, ll, -((0x1000005LL << 32) - 1));
  SAME (float, ll, 0x123456789abcdef0LL);
  SAME (float, ll, 0x7fffffbfffffffffLL);
  SAME (float, ll, LL_MAX);			/* rounds up to 2^63 */
  SAME (float, ll, LL_MIN);
  SAME (float, ull, 0);
  SAME (float, ull, 0x8000008000000000ULL);
  SAME (float, ull, 0x8000008000000001ULL);
  SAME (float, ull, 0xffffff7fffffffffULL);
  SAME (float, ull, 0xffffff8000000000ULL);	/* rounds up to 2^64 */
}

static void
to_integers (void)
{
  SAME (ll, double, 0.);
  SAME (ll, double, -0.);
  SAME (ll, double, 0.99);
  SAME (ll, double, -1.99);
  SAME (ll, double, 0x1p-1060);
  SAME (ll, double, 1048576.5);
  SAME (ll, double, -2097151.75);
  SAME (ll, double, 2097152.5);		/* with bits of the low long */
  SAME (ll, double, -123456789012.9);
  SAME (ll, double, 0x1.fffffffffffffp51);
  SAME (ll, double, -0x1.fffffffffffffp52);
  SAME (ll, double, 0x1.fffffffffffffp53);	/* shifted left */
  SAME (ll, double, -0x1.23456789abcdep60);
  SAME (ll, double, 0x1.fffffffffffffp62);
  SAME (ll, double, -0x1p63);
  CHECK (ll, double, 0x1p63, LL_MAX);
  CHECK (ll, double, -0x1.0000000000001p63, LL_MIN);
  CHECK (ll, double, 1e30, LL_MAX);
  CHECK (ll, double, -INF, LL_MIN);
  CHECK (ll, double, __builtin_nan (""), LL_MAX);

  SAME (ull, double, 0.5);
  SAME (ull, double, 1e18);
  SAME (ull, double, 0x1p63);
  SAME (ull, double, 0x1.23456789abcdep63);
  SAME (ull, double, 0x1.fffffffffffffp63);
  CHECK (ull, double, 0x1p64, ULL_MAX);
  CHECK (ull, double, INF, ULL_MAX);
  CHECK (ull, double, -1., ULL_MAX);

  SAME (ll, float, 0.f);
  SAME (ll, float, 0.99f);
  SAME (ll, float, -7.5f);
  SAME (ll, float, 8388607.5f);
  SAME (ll, float, 16777215.f);
  SAME (ll, float, -16777216.f);
  SAME (ll, float, 0x1.fffffep31f);
  SAME (ll, float, -0x1.234568p40f);
  SAME (ll, float, 0x1.fffffep54f);
  SAME (ll, float, -0x1.fffffep55f);		/* the low long is 0 */
  SAME (ll, float, 0x1.fffffep62f);
  SAME (ll, float, -0x1p63f);
  CHECK (ll, float, 0x1p63f, LL_MAX);
  CHECK (ll, float, -0x1.000002p63f, LL_MIN);
  CHECK (ll, float, INFF, LL_MAX);

  SAME (ull, float, 0x1p63f);
  SAME (ull, float, 0x1.fffffep63f);
  CHECK (ull, float, 0x1p64f, ULL_MAX);
  CHECK (ull, float, -2.f, ULL_MAX - 1);
}

/* The functions change only d0, d1, a0 and a1.  */
#define HELPER(NAME, SYMBOL) \
  extern void NAME (void) __asm ("\"" SYMBOL "\"")
HELPER (floatdidf, "_d0@__floatdidf");
HELPER (floatundidf, "_d0@__floatundidf");
HELPER (floatdisf, "_d0@__floatdisf");
HELPER (floatundisf, "_d0@__floatundisf");
HELPER (fixdfdi, "_d0@__fixdfdi");
HELPER (fixunsdfdi, "_d0@__fixunsdfdi");
HELPER (fixsfdi, "_d0@__fixsfdi");
HELPER (fixunssfdi, "_d0@__fixunssfdi");

int
main (void)
{
  from_integers ();
  to_integers ();

  /* Arguments for which they save registers.  */
  check_preserved (floatdidf, 0x12345678, 0x9abcdef0, 0, 0);
  check_preserved (floatundidf, 0x12345678, 0x9abcdef0, 0, 0);
  check_preserved (floatdisf, 0x12345678, 0x9abcdef0, 0, 0);
  check_preserved (floatundisf, 0x12345678, 0x9abcdef0, 0, 0);
  /* 2097152.5, 2^53 + 2 and -2^53 - 2.  */
  check_preserved (fixdfdi, 0x41400000, 0x40000000, 0, 0);
  check_preserved (fixdfdi, 0x43400000, 0x00000001, 0, 0);
  check_preserved (fixunsdfdi, 0xc3400000, 0x00000001, 0, 0);
  /* 2^40 and -2^60.  */
  check_preserved (fixsfdi, 0x53800000, 0, 0, 0);
  check_preserved (fixunssfdi, 0xdd800000, 0, 0, 0);
  return 0;
}
