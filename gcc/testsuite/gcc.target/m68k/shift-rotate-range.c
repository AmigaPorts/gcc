/* These counts have something better than a rotate and a mask.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -m68000" } */

unsigned long l9 (unsigned long x) { return x << 9; }
unsigned long l10 (unsigned long x) { return x << 10; }
unsigned long l24 (unsigned long x) { return x << 24; }
unsigned long r9 (unsigned long x) { return x >> 9; }
unsigned long r12 (unsigned long x) { return x >> 12; }
unsigned long r24 (unsigned long x) { return x >> 24; }
unsigned long r31 (unsigned long x) { return x >> 31; }

/* { dg-final { scan-assembler-not {ro[lr]\.l} } } */
