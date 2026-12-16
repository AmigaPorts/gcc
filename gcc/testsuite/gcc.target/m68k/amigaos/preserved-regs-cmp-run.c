/* { dg-do run } */
/* The soft-float compares change only d0, d1, a0 and a1, on each of their
   code paths: zeros, finite numbers, infinities and NaNs, with each sign and
   order, and doubles that differ in one word only.  */

#include "preserved-regs.h"

#define HELPER(NAME, SYMBOL) \
  extern void NAME (void) __asm ("\"" SYMBOL "\"")
HELPER (eqsf2, "_d0d1@__eqsf2");
HELPER (lesf2, "_d0d1@__lesf2");
HELPER (unordsf2, "_d0d1@__unordsf2");
HELPER (eqdf2, "_d0a0@__eqdf2");
HELPER (ledf2, "_d0a0@__ledf2");
HELPER (unorddf2, "_d0a0@__unorddf2");

/* Without the sign.  */
static const u32 fv[] = {
  0, 1, 0x3f800000, 0x40000000, 0x7f800000, 0x7f800001, 0x7fc00000
};

static const struct { u32 high, low; } dv[] = {
  { 0, 0 }, { 0, 1 }, { 0x3ff00000, 0 }, { 0x3ff00000, 1 },
  { 0x3ff00000, 0xffffffff }, { 0x40000000, 0 }, { 0x7ff00000, 0 },
  { 0x7ff00000, 1 }, { 0x7ff80000, 0 }
};

int
main (void)
{
  for (int signs = 0; signs < 4; signs++)
    {
      u32 sx = signs & 1 ? 0x80000000 : 0, sy = signs & 2 ? 0x80000000 : 0;

      for (int i = 0; i < (int) (sizeof fv / sizeof *fv); i++)
	for (int j = 0; j < (int) (sizeof fv / sizeof *fv); j++)
	  {
	    check_preserved (eqsf2, fv[i] | sx, fv[j] | sy, 0, 0);
	    check_preserved (lesf2, fv[i] | sx, fv[j] | sy, 0, 0);
	    check_preserved (unordsf2, fv[i] | sx, fv[j] | sy, 0, 0);
	  }

      for (int i = 0; i < (int) (sizeof dv / sizeof *dv); i++)
	for (int j = 0; j < (int) (sizeof dv / sizeof *dv); j++)
	  {
	    u32 xh = dv[i].high | sx, yh = dv[j].high | sy;
	    check_preserved (eqdf2, xh, dv[i].low, yh, dv[j].low);
	    check_preserved (ledf2, xh, dv[i].low, yh, dv[j].low);
	    check_preserved (unorddf2, xh, dv[i].low, yh, dv[j].low);
	  }
    }
  return 0;
}
