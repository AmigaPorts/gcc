/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -m68000" } */
/* A clear by pieces folded like a copy: clr.l (a0)+, clr.l 4(a1),
   addq.l #4,a0.  */

struct s16 { long v[4]; };
void z (struct s16 *d) { struct s16 c = { 0 }; *d = c; }

/* { dg-final { scan-assembler-not {clr\.l [0-9]+\(a[0-6]\)} } } */
/* { dg-final { scan-assembler-not {addq\.l #[0-9]+,a[0-6]} } } */
/* { dg-final { scan-assembler-times {clr\.l \(a[0-6]\)\+} 3 } } */
