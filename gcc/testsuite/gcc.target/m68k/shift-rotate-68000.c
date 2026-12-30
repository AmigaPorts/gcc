/* On the 68000 a shift by a register takes two clocks for each bit: a shift
   by 25 to 30 is a short rotate with a mask, or word shifts.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -m68000" } */

unsigned long l12 (unsigned long x) { return x << 12; }
unsigned long l15 (unsigned long x) { return x << 15; }
unsigned long l25 (unsigned long x) { return x << 25; }
unsigned long l28 (unsigned long x) { return x << 28; }
unsigned long l31 (unsigned long x) { return x << 31; }
unsigned long r14 (unsigned long x) { return x >> 14; }
unsigned long r25 (unsigned long x) { return x >> 25; }
unsigned long r28 (unsigned long x) { return x >> 28; }
long a25 (long x) { return x >> 25; }
long a30 (long x) { return x >> 30; }

/* { dg-final { scan-assembler-not {[al]s[lr]\.l %?d[0-7],} } } */
/* { dg-final { scan-assembler-times {ro[lr]\.l #} 8 } } */
/* { dg-final { scan-assembler-times {asr\.w #} 4 } } */
/* { dg-final { scan-assembler-times {moveq #} 5 } } */
