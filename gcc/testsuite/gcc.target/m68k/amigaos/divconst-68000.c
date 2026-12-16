/* On the 68000, a division or remainder by a constant multiplies by the
   reciprocal, through the four mulu.w of umulsidi3_words, rather than
   calling a divide helper; a 32x32->64 product doesn't call __muldi3,
   and a 64x64 one is umulsidi3_words for the low halves and two __mulsi3
   for the cross products.  At -Os they stay calls (divconst-68000-os.c).  */

/* { dg-do compile } */
/* { dg-options "-m68000 -O2" } */

typedef unsigned long long u64;

unsigned long udiv10 (unsigned long a) { return a / 10; }
unsigned long umod1000 (unsigned long a) { return a % 1000; }
long sdiv10 (long a) { return a / 10; }
long smod10 (long a) { return a % 10; }
u64 umul64 (unsigned long a, unsigned long b) { return (u64) a * b; }
u64 mul64 (u64 a, u64 b) { return a * b; }

/* { dg-final { scan-assembler-not "__u?divsi3|__u?modsi3|__u?divmodsi4|__muldi3" } } */
/* { dg-final { scan-assembler-times "@__mulsi3" 2 } } */
/* { dg-final { scan-assembler "mulu\\.w" } } */
