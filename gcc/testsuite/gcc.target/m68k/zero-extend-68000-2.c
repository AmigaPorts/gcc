/* On the 68000 moveq #0 before a load and a move after it extend faster than
   and.l.  The register for moveq must be free: nothing is saved or spilled
   for it.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -m68000" } */

unsigned long word (const unsigned short *p, unsigned long i) { return p[i]; }
unsigned long byte (const unsigned char *p, unsigned long i) { return p[i]; }

/* Here d0 and d1 are both in use at the second load, and it takes and.l.  */

unsigned long
two (const unsigned char *p, long i, long j)
{
  return (unsigned long) p[i] + p[j];
}

/* swap and clr.w are only for this mask, and only for a register.  */

void memory (unsigned long *p) { *p &= 0xffff; }
unsigned long mask (unsigned long x) { return ((x ^ (x >> 3)) + x) & 0x7ffff; }

/* { dg-final { scan-assembler-not {-\(%?sp\)|,[0-9]*\(%?sp\)|,%?sp} } } */
/* { dg-final { scan-assembler-times {and\.l #255,} 1 } } */
/* { dg-final { scan-assembler-not {swap} } } */
/* { dg-final { scan-assembler-times {and\.l #65535,\(} 1 } } */
/* { dg-final { scan-assembler-times {and\.l #65535,} 1 } } */
/* { dg-final { scan-assembler-times {and\.l #524287,} 1 } } */
