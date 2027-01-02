/* { dg-do compile } */
/* { dg-options "-O2 -m68060" } */

/* The scheduler keeps the three instructions of a byte swap together, for
   Emu68: see m68k_macro_fusion_pair_p.  */

void
difference (unsigned int *d, const unsigned int *x, const unsigned int *y)
{
  d[0] = __builtin_bswap32 (x[0]) - __builtin_bswap32 (y[0]);
  d[1] = __builtin_bswap32 (x[1]) - __builtin_bswap32 (y[1]);
}

/* { dg-final { scan-assembler-times {ror.w #8,(%?d[0-7])\n\tswap \1\n\tror.w #8,\1\n} 4 } } */
