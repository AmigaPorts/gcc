/* At -Os the 68000 keeps calling the divide helper and __muldi3, which are
   smaller than the multiply by the reciprocal of divconst-68000.c.  */

/* { dg-do compile } */
/* { dg-options "-m68000 -Os" } */

typedef unsigned long long u64;

unsigned long udiv10 (unsigned long a) { return a / 10; }
u64 umul64 (unsigned long a, unsigned long b) { return (u64) a * b; }
u64 mul64 (u64 a, u64 b) { return a * b; }

/* { dg-final { scan-assembler "@__udivmodsi4" } } */
/* { dg-final { scan-assembler-times "@__muldi3" 2 } } */
/* { dg-final { scan-assembler-not "__mulsi3" } } */
