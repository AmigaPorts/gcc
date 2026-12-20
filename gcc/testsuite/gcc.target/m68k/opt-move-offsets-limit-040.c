/* { dg-do compile } */
/* { dg-skip-if "the limit depends on the CPU tuning" { *-*-* } { "-m68000" "-m68010" "-mcpu=*" "-mstrict-align" "-march=*" "-mtune=*" "-m68060" "-m68020-*" } { "" } } */
/* { dg-options "-O2 -m68040" } */
/* Without a known alignment of 4, an overlapping move with a known
   displacement is inlined only up to 256 bytes when tuning for the
   68020 to 68040.  With that alignment, up to
   4096 bytes.  */

void
short_move (char *p)
{
  __builtin_memmove (p + 4, p + 2, 256);
}

void
long_move (char *p)
{
  __builtin_memmove (p + 4, p + 2, 257);
}

void
aligned_move (char *p)
{
  char *q = __builtin_assume_aligned (p, 4);
  __builtin_memmove (q + 8, q + 4, 4096);
}

/* { dg-final { scan-assembler-times "memmove" 1 } } */
