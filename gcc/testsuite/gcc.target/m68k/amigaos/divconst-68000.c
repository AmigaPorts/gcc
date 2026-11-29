/* On the 68000, a division or remainder by a constant multiplies by the
   reciprocal, through the four mulu.w of umulsidi3_words, rather than
   calling __udivsi3 and kin; a 32x32->64 product doesn't call __muldi3.
   At -Os both stay calls (divconst-68000-os.c).  */

/* { dg-do compile } */
/* { dg-options "-m68000 -O2" } */

typedef unsigned long long u64;

unsigned long udiv10 (unsigned long a) { return a / 10; }
unsigned long umod1000 (unsigned long a) { return a % 1000; }
long sdiv10 (long a) { return a / 10; }
long smod10 (long a) { return a % 10; }
u64 umul64 (unsigned long a, unsigned long b) { return (u64) a * b; }

/* { dg-final { scan-assembler-not "___u?divsi3|___u?modsi3|___muldi3" } } */
/* { dg-final { scan-assembler "mulu\\.w" } } */
