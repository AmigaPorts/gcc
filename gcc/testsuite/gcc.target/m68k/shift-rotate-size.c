/* A rotate and a mask are longer than moveq and a shift: not with -Os.  */
/* { dg-do compile } */
/* { dg-options "-Os -fomit-frame-pointer -m68000" } */

unsigned long l12 (unsigned long x) { return x << 12; }
unsigned long l28 (unsigned long x) { return x << 28; }
unsigned long r14 (unsigned long x) { return x >> 14; }
unsigned long r28 (unsigned long x) { return x >> 28; }
long a28 (long x) { return x >> 28; }

/* { dg-final { scan-assembler-not {ro[lr]\.} } } */
/* { dg-final { scan-assembler-not {asr\.w} } } */
/* { dg-final { scan-assembler-not {swap} } } */
