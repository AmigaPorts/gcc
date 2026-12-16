/* { dg-do run } */
/* The integer helpers change only d0, d1, a0 and a1, on each of their code
   paths.  */

#include "preserved-regs.h"

typedef unsigned long long u64;

#define HELPER(NAME, SYMBOL) \
  extern void NAME (void) __asm ("\"" SYMBOL "\"")
HELPER (mulsi3, "@__mulsi3");
HELPER (divmodsi4, "@__divmodsi4");
HELPER (udivmodsi4, "@__udivmodsi4");
HELPER (muldi3, "_d0a0@__muldi3");
HELPER (divdi3, "_d0a0@__divdi3");
HELPER (moddi3, "_d0a0@__moddi3");
HELPER (udivdi3, "_d0a0@__udivdi3");
HELPER (umoddi3, "_d0a0@__umoddi3");

static void
check32 (u32 a, u32 b)
{
  check_preserved (mulsi3, a, b, 0, 0);
  if (b)
    {
      check_preserved (udivmodsi4, a, b, 0, 0);
      check_preserved (divmodsi4, a, b, 0, 0);
      check_preserved (divmodsi4, -a, b, 0, 0);
      check_preserved (divmodsi4, a, -b, 0, 0);
      check_preserved (divmodsi4, -a, -b, 0, 0);
    }
}

static void
call64 (void (*helper) (void), u64 a, u64 b)
{
  check_preserved (helper, a >> 32, a, b >> 32, b);
}

static void
check64 (u64 a, u64 b)
{
  call64 (muldi3, a, b);
  if (b)
    {
      call64 (udivdi3, a, b);
      call64 (umoddi3, a, b);
      for (int signs = 0; signs < 4; signs++)
	{
	  u64 sa = signs & 1 ? -a : a, sb = signs & 2 ? -b : b;
	  call64 (divdi3, sa, sb);
	  call64 (moddi3, sa, sb);
	}
    }
}

int
main (void)
{
  static const u32 edge[] = {
    0, 1, 2, 10, 0x7fff, 0x8000, 0xffff, 0x10000, 0x10001, 0x7fffffff,
    0x80000000, 0x80000001, 0xffff0000, 0xffffffff
  };
  enum { n = sizeof edge / sizeof *edge };

  for (int i = 0; i < n; i++)
    for (int j = 0; j < n; j++)
      {
	check32 (edge[i], edge[j]);
	check64 ((u64) edge[i] << 32 | edge[j], edge[(i + j) % n]);
	check64 (edge[i], (u64) edge[j] << 32 | edge[(i * 5 + j) % n]);
      }

  /* Divisors of every width, whose low bits are all ones: next to their
     multiples, the first estimate of the quotient is one too large.  */
  for (int width = 1; width <= 32; width++)
    {
      u32 d = ~0UL >> (32 - width), top = 1UL << (width - 1);
      for (u32 q = 1; q <= ~0UL / d && q < 0x10000; q = q * 3 + 1)
	{
	  check32 (q * d, d);
	  check32 (q * d - 1, d);
	  check32 (q * d - 1, d - (d >> 3));
	  check32 (q * d - 1, top | 1);
	}
      u64 wide = (u64) d << 32 | 0xffffffff;
      check64 (wide * 3, wide);
      check64 (wide * 3 - 1, wide);
      check64 (-1, wide);
      check64 (-1, (u64) top << 32 | 1);
      check64 ((u64) (d - 1) << 32 | 0xffffffff, d);
      check64 (-1, d);
    }

  /* Each correction of a quotient digit in libgcc2.c's __udivmoddi4 that can
     happen, as found by a search.  */
  static const u64 corrections[][2] = {
    { 0x0000ffff0000ffff, 0x288b7 },
    { 0x000d5b7415ccdf72, 0x10003f },
    { 0x0000ffffd00fffff, 0x7d97483 },
    { 0x000001ee49db94dc, 0x20003ff },
    { 0xffffffffffffffff, 0x131a7 },
    { 0x0a2f4044cefe74cc, 0x1b847 },
    { 0xffffffffffffffff, 0x10003fff },
    { 0x001fffffe075ffff, 0x10003f },
    { 0x004d50b664ffc9a2, 0x2a1192 },
    { 0x1dede145b527a23a, 0x8000fff },
    { 0xffffffffffffffff, 0x2f37fa1c7 },
    { 0x721ed66b13339f0f, 0x20003fffc },
    { 0xffffffffffffffff, 0x10003ffff },
    { 0xffffffffffffffff, 0x40007fffdb01 },
    { 0x1421c514115ec65d, 0x10001fffe },
    { 0x11c046ffead001b6, 0x4000ffffb39b11 },
    { 0x8000000000000000, 0x8000000000000000 },
    { 0x8000000000000000, 0x8000000000000001 }
  };
  for (int i = 0; i < (int) (sizeof corrections / sizeof *corrections); i++)
    check64 (corrections[i][0], corrections[i][1]);

  /* Random operands of every width.  */
  u32 x = 0x12345678;
  for (int i = 0; i < 400; i++)
    {
      u32 v[4];
      for (int j = 0; j < 4; j++)
	{
	  x ^= x << 13;
	  x ^= x >> 17;
	  x ^= x << 5;
	  v[j] = x;
	}
      check32 (v[0] >> (i & 31), v[1] >> (v[2] & 31));
      check64 (((u64) v[0] << 32 | v[1]) >> (i & 63),
	       ((u64) v[2] << 32 | v[3]) >> (v[0] & 63));
    }
  return 0;
}
