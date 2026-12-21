/* { dg-do run } */
/* { dg-additional-options "-msoft-float" } */
/* libgcc's soft-float arithmetic: the results of operands that take each path
   through it, in software and, on a machine that has one, with the FPU.  The
   compiler calculates what is expected.  */

#include "preserved-regs.h"

extern char __amigaos_has_fpu;

/* RIGHT says whether the bits in result.i are right.  */
#define CHECK(TYPE, INT, X, OP, Y, RIGHT) \
  do { \
    static volatile TYPE x = (X), y = (Y); \
    union { TYPE f; INT i; } result = { x OP y }, expected = { (X) OP (Y) }; \
    if (!(RIGHT)) \
      __builtin_abort (); \
  } while (0)

/* The FPU rounds doubles and subnormal floats twice: the last bit may be
   wrong.  */
#define D(X, OP, Y) \
  CHECK (double, unsigned long long, X, OP, Y, \
	 result.i == expected.i \
	 || (__amigaos_has_fpu && result.i - expected.i + 1 <= 2))
#define F(X, OP, Y) \
  CHECK (float, unsigned long, X, OP, Y, \
	 result.i == expected.i \
	 || (__amigaos_has_fpu && !(expected.i & 0x7f800000) \
	     && result.i - expected.i + 1 <= 2))

#define CHECK_NAN(TYPE, X, OP, Y) \
  do { \
    static volatile TYPE x = (X), y = (Y); \
    TYPE result = x OP y; \
    if (!__builtin_isnan (result)) \
      __builtin_abort (); \
  } while (0)

#define INF __builtin_inf ()
#define INFF __builtin_inff ()
#define NAN __builtin_nan ("")
#define NANF __builtin_nanf ("")

static void
check_double (void)
{
  D (7., +, 2.);
  D (7., +, -2.);
  D (2., -, 7.);
  D (1., +, 0x1p-53);				/* ties to even */
  D (0x1.0000000000001p0, +, 0x1p-53);
  D (1., -, 0x1p-54);
  D (1., +, 0x1.8p-53);
  D (1., -, 0x1.0000000000001p-60);
  D (0x1.23456789abcdep0, +, 0x1.fedcba9876543p-13);	/* by 1 to 15 bits */
  D (0x1.23456789abcdep0, -, 0x1.fedcba9876543p-20);	/* 16 to 31 */
  D (0x1.23456789abcdep0, +, 0x1.fedcba9876543p-40);	/* 32 to 47 */
  D (0x1.fedcba9876543p-50, -, 0x1.23456789abcdep0);	/* 48 to 54 */
  D (0x1.23456789abcdep0, -, 0x1.23456789abcddp0);	/* cancellation */
  D (0x1.0000000000001p-1021, -, 0x1p-1021);
  D (5., -, 5.);
  D (-0., +, -0.);
  D (0x1p-1074, +, 0x1.fffffffffffffp-1023);
  D (0x1.fffffffffffffp1023, +, 0x1p970);	/* overflow */
  D (INF, -, 1.);
  D (1., -, INF);
  CHECK_NAN (double, INF, -, INF);
  CHECK_NAN (double, 1., +, NAN);

  D (7., *, -2.);
  D (0x1.23456789abcdep0, *, 0x1.fedcba9876543p0);
  D (0x1.0000000000001p0, *, 0x1.8p0);		/* ties to even */
  D (0x1.0000000000003p0, *, 0x1.8p0);
  D (0x1.597f6b0b397cbp0, *, 0x1.aceaef94b31f9p0);	/* just above a half */
  D (0x1.c8c61ec1de2d6p0, *, 0x1.f1e0a82c37effp0);
  D (0x1.bb34252ea4aa4p0, *, 0x1.2cf7989099f58p0);	/* near a half */
  D (0x1.451fb8b39ce74p0, *, 0x1.176af23ef8beap0);
  D (0x1p-1074, *, 0x1.8p3);
  D (0x1.8p3, *, 0x1p-1074);
  D (0x1.8p-1000, *, 0x1p-73);			/* subnormal results */
  D (0x1.23456789abcdep-600, *, 0x1.fedcba9876543p-424);
  D (0x1p-600, *, -0x1p-600);
  D (0x1p600, *, -0x1p600);
  D (-0., *, 3.);
  D (INF, *, -2.);
  CHECK_NAN (double, INF, *, 0.);
  CHECK_NAN (double, 0., *, INF);
  CHECK_NAN (double, NAN, *, 2.);

  D (7., /, 2.);
  D (2., /, -7.);
  D (0x1.f6eaf8c88a154p0, /, 0x1.3d2a76e2f5afap0);	/* a digit of 0xffff */
  D (0x1.042a85f17c890p0, /, 0x1.8d6289bdad07bp0);
  D (0x1.8770332c8c651p0, /, 0x1.4ff3ba7f4043dp0);	/* the last one */
  D (0x1.5a23ff05845e9p0, /, 0x1.79abe22455866p0);	/* just below a half */
  D (0x1.3cf9be67e8dfep0, /, 0x1.78a7d64deb731p0);
  D (0x1p-1074, /, 0x1p-1073);
  D (0x1.8p-1000, /, 0x1p73);
  D (0x1.23456789abcdep-600, /, 0x1.fedcba9876543p422);
  D (0x1p-600, /, 0x1p600);
  D (0x1p600, /, -0x1p-600);
  D (3., /, -INF);
  D (INF, /, -3.);
  D (0., /, -3.);
  D (3., /, -0.);
  CHECK_NAN (double, 0., /, 0.);
  CHECK_NAN (double, INF, /, INF);
  CHECK_NAN (double, 2., /, NAN);
}

static void
check_float (void)
{
  F (7.f, +, 2.f);
  F (2.f, -, 7.f);
  F (1.f, +, 0x1p-24f);				/* ties to even */
  F (0x1.000002p0f, +, 0x1p-24f);
  F (1.f, -, 0x1p-25f);
  F (0x1.234566p0f, -, 0x1.fedcbap-9f);
  F (0x1.fedcbap-20f, -, 0x1.234566p0f);
  F (1.f, -, 0x1.000002p-30f);
  F (0x1.234566p0f, -, 0x1.234564p0f);		/* cancellation */
  F (5.f, -, 5.f);
  F (-0.f, +, -0.f);
  F (0x1p-149f, +, 0x1.fffffcp-127f);
  F (0x1.fffffep127f, +, 0x1p103f);		/* overflow */
  F (1.f, -, INFF);
  CHECK_NAN (float, INFF, -, INFF);
  CHECK_NAN (float, 1.f, +, NANF);

  F (7.f, *, -2.f);
  F (0x1.234566p0f, *, 0x1.fedcbap0f);
  F (0x1.000002p0f, *, 0x1.8p0f);		/* ties to even */
  F (0x1.000006p0f, *, 0x1.8p0f);
  F (0x1p-149f, *, 0x1.8p3f);
  F (0x1.8p3f, *, 0x1p-149f);
  F (0x1.234566p-100f, *, 0x1.8p-30f);		/* subnormal results */
  F (0x1.234566p-60f, *, 0x1.fedcbap-68f);
  F (0x1p-100f, *, -0x1p-100f);
  F (0x1p100f, *, -0x1p100f);
  F (-0.f, *, 3.f);
  F (INFF, *, -2.f);
  CHECK_NAN (float, INFF, *, 0.f);
  CHECK_NAN (float, 0.f, *, INFF);

  F (2.f, /, -7.f);
  F (0x1.0924f6p0f, /, 0x1.4563f6p0f);		/* a last digit of 0xffff */
  F (0x1.7c3878p0f, /, 0x1.8dfbb6p0f);		/* just below a half */
  F (0x1.1c7890p0f, /, 0x1.18e1a0p0f);
  F (0x1p-149f, /, 0x1p-148f);
  F (0x1.234566p-100f, /, 0x1.8p30f);
  F (0x1p-100f, /, 0x1p100f);
  F (0x1p100f, /, -0x1p-100f);
  F (3.f, /, -INFF);
  F (INFF, /, -3.f);
  F (3.f, /, -0.f);
  CHECK_NAN (float, 0.f, /, 0.f);
  CHECK_NAN (float, INFF, /, INFF);
}

/* Constructors may run before the one that looks for an FPU.  */
static volatile double two = 2, seven = 7;
static double quotient;

__attribute__ ((constructor (101))) static void
early (void)
{
  quotient = seven / two;
}

/* The functions change only d0, d1, a0 and a1.  The second double is in d2
   and d3: the canary there.  */
#define HELPER(NAME, SYMBOL) \
  extern void NAME (void) __asm ("\"" SYMBOL "\"")
HELPER (addsf3, "_d0d1@__addsf3");
HELPER (subsf3, "_d0d1@__subsf3");
HELPER (mulsf3, "_d0d1@__mulsf3");
HELPER (divsf3, "_d0d1@__divsf3");
HELPER (adddf3, "_d0d2@__adddf3");
HELPER (subdf3, "_d0d2@__subdf3");
HELPER (muldf3, "_d0d2@__muldf3");
HELPER (divdf3, "_d0d2@__divdf3");

static void
check_registers (void)
{
  check_preserved (addsf3, 0x40e00000, 0x40000000, 0, 0);
  check_preserved (subsf3, 0x40e00000, 0x40000000, 0, 0);
  check_preserved (mulsf3, 0x40e00000, 0x40000000, 0, 0);
  check_preserved (divsf3, 0x40e00000, 0x40000000, 0, 0);
  check_preserved (adddf3, 0x401c0000, 0, 0, 0);
  check_preserved (subdf3, 0x401c0000, 0, 0, 0);
  check_preserved (muldf3, 0x401c0000, 0, 0, 0);
  check_preserved (divdf3, 0x401c0000, 0, 0, 0);
}

int
main (void)
{
  if (quotient != 3.5)
    __builtin_abort ();

  for (int i = 0; i < 2; i++)
    {
      check_double ();
      check_float ();
      check_registers ();
      __amigaos_has_fpu = 0;
    }
  return 0;
}
