/* ColdFire has no rotate, not even when the code is tuned for a 68000.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -mcpu=5206 -mtune=68000" } */

unsigned l12 (unsigned x) { return x << 12; }
unsigned l28 (unsigned x) { return x << 28; }
unsigned r14 (unsigned x) { return x >> 14; }
unsigned r28 (unsigned x) { return x >> 28; }
int a28 (int x) { return x >> 28; }

/* { dg-final { scan-assembler-not {ro[lr]\.} } } */
/* { dg-final { scan-assembler-not {asr\.w} } } */
