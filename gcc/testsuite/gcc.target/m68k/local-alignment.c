/* A char array on the stack has no alignment of its own, and the second
   of two was at an odd address: it was filled one byte at a time, 30
   move.b for this string, where the first one is 7 move.l and a move.w.
   Local aggregates are aligned as a word.  */
/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer" } */
/* { dg-final { scan-assembler-times {move\.l #1145590361,} 2 } } */
/* { dg-final { scan-assembler-not {move\.b \(a[0-7]\)\+,\(a[0-7]\)\+} } } */

void use (char *, char *);

void
f (void)
{
  char a[31], b[31];
  __builtin_strcpy (a, "DHRYSTONE PROGRAM, 1ST STRING");
  __builtin_strcpy (b, "DHRYSTONE PROGRAM, 2ND STRING");
  use (a, b);
}
