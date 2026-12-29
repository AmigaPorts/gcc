/* On the 68000 a shift by a register takes two clocks for each bit: a shift
   by 25 to 30 is a short rotate with a mask, or word shifts.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -m68000" } */

unsigned l12 (unsigned x) { return x << 12; }
unsigned l15 (unsigned x) { return x << 15; }
unsigned l25 (unsigned x) { return x << 25; }
unsigned l28 (unsigned x) { return x << 28; }
unsigned l31 (unsigned x) { return x << 31; }
unsigned r14 (unsigned x) { return x >> 14; }
unsigned r25 (unsigned x) { return x >> 25; }
unsigned r28 (unsigned x) { return x >> 28; }
int a25 (int x) { return x >> 25; }
int a30 (int x) { return x >> 30; }

/* { dg-final { scan-assembler-not {[al]s[lr]\.l %?d[0-7],} } } */
/* { dg-final { scan-assembler-times {ro[lr]\.l #} 8 } } */
/* { dg-final { scan-assembler-times {asr\.w #} 4 } } */
/* { dg-final { scan-assembler-times {moveq #} 5 } } */
