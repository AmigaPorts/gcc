/* As late-combine-call-saved-reg.c, with the guessed profile: nine rounds
   per call.  There the register pays, and hi + 1 stays in front of the
   loop.  */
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
      if (j >= hi)
	return;
    }
}

/* { dg-final { scan-assembler {\taddq\.l #4,d[0-7]} } } */
/* { dg-final { scan-assembler-not {\taddq\.l #4,a[0-6]} } } */
