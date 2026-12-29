/* With a barrel shifter a shift is one instruction.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -m68020" } */

unsigned l12 (unsigned x) { return x << 12; }
unsigned l28 (unsigned x) { return x << 28; }
unsigned r14 (unsigned x) { return x >> 14; }
unsigned r28 (unsigned x) { return x >> 28; }
int a28 (int x) { return x >> 28; }

/* { dg-final { scan-assembler-not {ro[lr]\.} } } */
/* { dg-final { scan-assembler-not {asr\.w} } } */
/* { dg-final { scan-assembler-not {swap} } } */
