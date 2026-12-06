/* hi + 1 is the same in every round of the outer loop, and the loop has a
   call, so a register that holds it is a call-saved one, saved and restored
   on every call of f.  The exit is taken in half of the rounds, so f makes
   two rounds per call: late_combine puts the addition back into the loop,
   when the side that keeps the register also pays for its save and restore
   (AmigaPorts/m68k-amigaos-gcc#472).  */
/* { dg-do compile } */
/* { dg-options "-m68000 -O2 -fomit-frame-pointer" } */

void g (long *);

void
f (long *hi)
{
  for (;;)
    {
      long *j = hi + 1;
      while (*--j > 0)
	;
      g (j);
      if (__builtin_expect_with_probability (j >= hi, 1, 0.5))
	return;
    }
}

/* { dg-final { scan-assembler {\taddq\.l #4,a[0-6]} } } */
/* { dg-final { scan-assembler-not {\taddq\.l #4,d[0-7]} } } */
