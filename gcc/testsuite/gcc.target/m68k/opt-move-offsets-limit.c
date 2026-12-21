/* { dg-do compile } */
/* { dg-skip-if "the limit depends on the CPU tuning" { *-*-* } { "-m68000" "-m68010" "-mcpu=*" "-mstrict-align" "-march=*" "-mtune=*" "-m680[234]0" "-m68020-*" } { "" } } */
/* { dg-options "-O2 -m68060" } */
/* Without a known alignment of 4, an overlapping move with a known
   displacement is inlined only up to 64 bytes when tuning for the
   68060, where misaligned longs are slow.  With that alignment, up to
   4096 bytes.  */

void
short_move (char *p)
{
  __builtin_memmove (p + 4, p + 2, 64);
}

void
long_move (char *p)
{
  __builtin_memmove (p + 4, p + 2, 65);
}

void
aligned_move (char *p)
{
  char *q = __builtin_assume_aligned (p, 4);
  __builtin_memmove (q + 8, q + 4, 4096);
}

/* { dg-final { scan-assembler-times "memmove" 1 } } */
