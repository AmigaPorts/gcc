/* These counts have something better than a rotate and a mask.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -m68000" } */

unsigned l9 (unsigned x) { return x << 9; }
unsigned l10 (unsigned x) { return x << 10; }
unsigned l24 (unsigned x) { return x << 24; }
unsigned r9 (unsigned x) { return x >> 9; }
unsigned r12 (unsigned x) { return x >> 12; }
unsigned r24 (unsigned x) { return x >> 24; }
unsigned r31 (unsigned x) { return x >> 31; }

/* { dg-final { scan-assembler-not {ro[lr]\.l} } } */
