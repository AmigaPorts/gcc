/* { dg-do run } */
/* libgcc's bit counts: a bit in every position, and numbers with many.  */

#include "preserved-regs.h"

typedef unsigned long long u64;

[[gnu::noipa]] static int clz (u32 x) { return __builtin_clzl (x); }
[[gnu::noipa]] static int ctz (u32 x) { return __builtin_ctzl (x); }
[[gnu::noipa]] static int first (u32 x) { return __builtin_ffsl (x); }
[[gnu::noipa]] static int clrsb (long x) { return __builtin_clrsbl (x); }
[[gnu::noipa]] static int popcount (u32 x) { return __builtin_popcountl (x); }
[[gnu::noipa]] static int parity (u32 x) { return __builtin_parityl (x); }
[[gnu::noipa]] static int clzll (u64 x) { return __builtin_clzll (x); }
[[gnu::noipa]] static int ctzll (u64 x) { return __builtin_ctzll (x); }
[[gnu::noipa]] static int firstll (u64 x) { return __builtin_ffsll (x); }
[[gnu::noipa]] static int clrsbll (long long x) { return __builtin_clrsbll (x); }
[[gnu::noipa]] static int popcountll (u64 x) { return __builtin_popcountll (x); }
[[gnu::noipa]] static int parityll (u64 x) { return __builtin_parityll (x); }

#define HELPER(NAME, SYMBOL) \
  extern void NAME (void) __asm ("\"" SYMBOL "\"")
HELPER (clzsi2, "@__clzsi2");
HELPER (ctzsi2, "@__ctzsi2");
HELPER (ffssi2, "@__ffssi2");
HELPER (clrsbsi2, "@__clrsbsi2");
HELPER (popcountsi2, "@__popcountsi2");
HELPER (paritysi2, "@__paritysi2");
HELPER (clzdi2, "_d0@__clzdi2");
HELPER (ctzdi2, "_d0@__ctzdi2");
HELPER (ffsdi2, "_d0@__ffsdi2");
HELPER (clrsbdi2, "_d0@__clrsbdi2");
HELPER (popcountdi2, "_d0@__popcountdi2");
HELPER (paritydi2, "_d0@__paritydi2");

int
main (void)
{
  for (int i = 0; i < 32; i++)
    {
      u32 bit = 1UL << i, low = bit | (bit - 1);
      int sign_copies = i == 31 ? 0 : 30 - i;

      if (clz (bit) != 31 - i || clz (low) != 31 - i
	  || ctz (bit) != i || ctz (bit | 0x80000000) != i
	  || first (bit) != i + 1 || first (~low | bit) != i + 1
	  || clrsb (bit) != sign_copies || clrsb (~bit) != sign_copies
	  || popcount (low) != i + 1 || popcount (~low) != 31 - i
	  || parity (low) != ((i + 1) & 1) || parity (bit) != 1)
	__builtin_abort ();
    }

  for (int i = 0; i < 64; i++)
    {
      u64 bit = 1ULL << i, low = bit | (bit - 1);
      int sign_copies = i == 63 ? 0 : 62 - i;

      if (clzll (bit) != 63 - i || clzll (low) != 63 - i
	  || ctzll (bit) != i || ctzll (bit | 0x8000000000000000) != i
	  || firstll (bit) != i + 1 || firstll (~low | bit) != i + 1
	  || clrsbll (bit) != sign_copies || clrsbll (~bit) != sign_copies
	  || popcountll (low) != i + 1 || popcountll (~low) != 63 - i
	  || parityll (low) != ((i + 1) & 1) || parityll (bit) != 1)
	__builtin_abort ();
    }

  if (first (0) != 0 || firstll (0) != 0
      || clrsb (0) != 31 || clrsb (-1) != 31
      || clrsbll (0) != 63 || clrsbll (-1) != 63
      || popcount (0) != 0 || popcount (0x12345678) != 13
      || popcountll (0) != 0 || popcountll (0x0123456789abcdef) != 32
      || parity (0) != 0 || parity (0x12345678) != 1
      || parityll (0x0123456789abcdef) != 0
      || parityll (0x0123456789abcdee) != 1)
    __builtin_abort ();

  /* The functions change only d0, d1, a0 and a1.  */
  check_preserved (clzsi2, 0x00012345, 0, 0, 0);
  check_preserved (ctzsi2, 0x12345000, 0, 0, 0);
  check_preserved (ffssi2, 0x12345000, 0, 0, 0);
  check_preserved (clrsbsi2, 0xfff12345, 0, 0, 0);
  check_preserved (popcountsi2, 0x12345678, 0, 0, 0);
  check_preserved (paritysi2, 0x12345678, 0, 0, 0);
  check_preserved (clzdi2, 0, 0x00012345, 0, 0);
  check_preserved (ctzdi2, 0x12345000, 0, 0, 0);
  check_preserved (ffsdi2, 0x12345000, 0, 0, 0);
  check_preserved (clrsbdi2, 0xffffffff, 0xfff12345, 0, 0);
  check_preserved (popcountdi2, 0x12345678, 0x9abcdef0, 0, 0);
  check_preserved (paritydi2, 0x12345678, 0x9abcdef0, 0, 0);
  return 0;
}
