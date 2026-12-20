/* { dg-do run } */
/* libgcc's 64-bit shifts, which gcc calls at -Os: every number of bits,
   against shifts by one bit.  */

#include "preserved-regs.h"

typedef unsigned long long u64;
typedef long long s64;

[[gnu::noipa]] static u64 shl (u64 x, int n) { return x << n; }
[[gnu::noipa]] static s64 sar (s64 x, int n) { return x >> n; }
[[gnu::noipa]] static u64 shr (u64 x, int n) { return x >> n; }

/* A function each, so that the loops below don't become shifts by N.  */
[[gnu::noipa]] static u64 twice (u64 x) { return x + x; }
[[gnu::noipa]] static u64 half (u64 x) { return x >> 1; }
[[gnu::noipa]] static s64 signed_half (s64 x) { return x >> 1; }

#define HELPER(NAME, SYMBOL) \
  extern void NAME (void) __asm ("\"" SYMBOL "\"")
HELPER (ashldi3, "_d0a0@__ashldi3");
HELPER (ashrdi3, "_d0a0@__ashrdi3");
HELPER (lshrdi3, "_d0a0@__lshrdi3");

int
main (void)
{
  static const u64 values[] = {
    1, 0x8000000000000000, 0x0123456789abcdef, 0xfedcba9876543210
  };

  for (unsigned i = 0; i < sizeof values / sizeof values[0]; i++)
    {
      u64 left = values[i], right = values[i];
      s64 signed_right = values[i];

      for (int n = 0; n < 64; n++)
	{
	  if (shl (values[i], n) != left || shr (values[i], n) != right
	      || sar (values[i], n) != signed_right)
	    __builtin_abort ();
	  left = twice (left);
	  right = half (right);
	  signed_right = signed_half (signed_right);
	}
    }

  /* The functions change only d0, d1, a0 and a1: by less than 32 bits, where
     they save registers, and by more.  */
  check_preserved (ashldi3, 0x12345678, 0x9abcdef0, 5, 0);
  check_preserved (ashldi3, 0x12345678, 0x9abcdef0, 40, 0);
  check_preserved (ashrdi3, 0x92345678, 0x9abcdef0, 5, 0);
  check_preserved (ashrdi3, 0x92345678, 0x9abcdef0, 40, 0);
  check_preserved (lshrdi3, 0x92345678, 0x9abcdef0, 5, 0);
  check_preserved (lshrdi3, 0x92345678, 0x9abcdef0, 40, 0);
  return 0;
}
