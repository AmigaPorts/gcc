/* The 68000's divisions and remainders by constants, done by multiplying
   by the reciprocal, against the same operations with the divisor in a
   volatile, which call libgcc's helpers.  Signed and unsigned, divisors
   from 3 to 0x80000001, dividends at the boundaries and pseudo-random.
   Also the 32x32->64 product against a shift-and-add one.  */

/* { dg-do run } */
/* { dg-skip-if "the 68000 has no -fbaserel32" { *-*-* } { "-fbaserel32" "-resident32" } { "" } } */
/* { dg-options "-m68000 -O2" } */

extern void abort (void);

typedef unsigned long u32;
typedef unsigned long long u64;

#define CHECK_U(d)							\
  {									\
    volatile u32 vd = (d);						\
    if (a / (d) != a / vd || a % (d) != a % vd)				\
      abort ();								\
  }

#define CHECK_S(d)							\
  {									\
    volatile long vd = (d);						\
    if (s / (d) != s / vd || s % (d) != s % vd)				\
      abort ();								\
  }

__attribute__ ((noipa)) static void
check (u32 a)
{
  long s = (long) a;

  CHECK_U (3) CHECK_U (7) CHECK_U (10) CHECK_U (100) CHECK_U (1000)
  CHECK_U (0x7fff) CHECK_U (0xffff) CHECK_U (0x10001) CHECK_U (123457)
  CHECK_U (0x7fffffff) CHECK_U (0x80000001)
  CHECK_S (3) CHECK_S (7) CHECK_S (10) CHECK_S (1000) CHECK_S (123457)
  CHECK_S (-3) CHECK_S (-10) CHECK_S (0x7fffffff)
}

static u64
ref_mul (u32 a, u32 b)
{
  u64 p = 0, x = a;

  for (; b != 0; b >>= 1, x <<= 1)
    if (b & 1)
      p += x;
  return p;
}

__attribute__ ((noipa)) static u64
mul64 (u32 a, u32 b)
{
  return (u64) a * b;
}

int
main (void)
{
  static const u32 edges[] = {
    0, 1, 2, 9, 10, 11, 999, 1000, 0x7fff, 0x8000, 0xffff, 0x10000,
    0x7fffffff, 0x80000000, 0x80000001, 0xfffffff6, 0xfffffffe, 0xffffffff
  };
  u32 x = 0x9e3779b9;

  for (unsigned i = 0; i < sizeof (edges) / sizeof (edges[0]); i++)
    {
      check (edges[i]);
      for (unsigned j = 0; j < sizeof (edges) / sizeof (edges[0]); j++)
	if (mul64 (edges[i], edges[j]) != ref_mul (edges[i], edges[j]))
	  abort ();
    }
  for (int i = 0; i < 300; i++)
    {
      x = x * 69069 + 1;
      check (x);
      check (x >> (x & 31));
      if (mul64 (x, x >> 7) != ref_mul (x, x >> 7))
	abort ();
    }
  return 0;
}
