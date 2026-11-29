/* { dg-do compile } */
/* { dg-options "-O2 -mbranch-layout=emu68" } */

/* A division of words that also gives the remainder is up to four
   instructions (and.l, divu.w, move.l, swap).  The loop is longer than
   the range of the translator, so its back edge becomes the inverse
   branch around an unconditional jump.  */

#define DIVMOD(I) q[I] = a[I] / b; r[I] = a[I] % b

void
divmod_loop (unsigned short *a, unsigned short b, unsigned short *restrict q,
	     unsigned short *restrict r)
{
  do
    {
      DIVMOD (0);
      DIVMOD (1);
      DIVMOD (2);
      DIVMOD (3);
      DIVMOD (4);
      q[5] = b;
      a += 5;
      q += 5;
      r += 5;
    }
  while (*a != 0);
}

/* { dg-final { scan-assembler {\tjeq (\.?L[0-9]+)\n\tjra \.?L[0-9]+\n\1:} } } */
/* { dg-final { scan-assembler-not {\tjne} } } */
