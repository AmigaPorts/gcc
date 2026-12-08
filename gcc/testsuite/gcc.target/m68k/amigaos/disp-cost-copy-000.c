/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -m68000" } */
/* A block copy by pieces copied both pointers and added to them
   after each move, but fwprop folded the first add into the second
   move's address before auto_inc_dec ran.  That left the moves on
   displacements, two adds behind, and the original pointers live in a2
   and a3.  With (d16,An) priced above (An) every move is (An)+.  */

#include <string.h>
struct b10 { long a, b; short c; };
struct b12 { long v[3]; };
struct b16 { long v[4]; };
struct b32 { long v[8]; };
struct b48 { long v[12]; };
void c10 (struct b10 *d, const struct b10 *s) { *d = *s; }
void c12 (struct b12 *d, const struct b12 *s) { *d = *s; }
void c16 (struct b16 *d, const struct b16 *s) { *d = *s; }
void c32 (struct b32 *d, const struct b32 *s) { *d = *s; }
void c48 (struct b48 *d, const struct b48 *s) { *d = *s; }

void m3 (char *d, const char *s) { memcpy (d, s, 3); }
void m7 (char *d, const char *s) { memcpy (d, s, 7); }
void m12 (char *d, const char *s) { memcpy (d, s, 12); }

struct s7 { char c[7]; };
void test (struct s7, short);
void call (const struct s7 *p, short x) { test (*p, x); }

/* { dg-final { scan-assembler-not {[0-9]+\(a[0-6]\)} } } */
/* { dg-final { scan-assembler-not {addq\.l #[0-9]+,a[0-6]} } } */
/* { dg-final { scan-assembler-not {move\.l a[0-6],a[0-6]} } } */
/* { dg-final { scan-assembler-not {\tlea \(-?[0-9]+,a[0-6]\)} } } */
/* { dg-final { scan-assembler-not {move\.l a[23],-\(sp\)} } } */
/* { dg-final { scan-assembler-times {move\.l \(a[0-6]\)\+,\(a[0-6]\)\+} 25 } } */
/* { dg-final { scan-assembler-times {move\.b \(a[0-6]\)\+,\(a[0-6]\)\+} 20 } } */
/* The struct argument: the short is pushed first, then 8 bytes are
   reserved and the 7 bytes copied in, the source through (An)+ only.  */
/* { dg-final { scan-assembler {move\.w 10\(sp\),a0\n\tmove\.l a0,-\(sp\)\n\tsubq\.l #8,sp} } } */
