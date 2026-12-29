/* A rotate and a mask are longer than moveq and a shift: not with -Os.  */
/* { dg-do compile } */
/* { dg-options "-Os -fomit-frame-pointer -m68000" } */

unsigned l12 (unsigned x) { return x << 12; }
unsigned l28 (unsigned x) { return x << 28; }
unsigned r14 (unsigned x) { return x >> 14; }
unsigned r28 (unsigned x) { return x >> 28; }
int a28 (int x) { return x >> 28; }

/* { dg-final { scan-assembler-not {ro[lr]\.} } } */
/* { dg-final { scan-assembler-not {asr\.w} } } */
/* { dg-final { scan-assembler-not {swap} } } */
