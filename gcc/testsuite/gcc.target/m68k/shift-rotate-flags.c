/* The shifts set the flags for the whole result: it needs no test.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -m68000" } */

void g (void);

long a28 (long x) { x >>= 28; if (x) g (); return x; }
unsigned long r14 (unsigned long x) { x >>= 14; if (x) g (); return x; }
unsigned long r28 (unsigned long x) { x >>= 28; if (x) g (); return x; }
unsigned long l28 (unsigned long x) { x <<= 28; if (x) g (); return x; }

/* { dg-final { scan-assembler-not {tst\.l} } } */
