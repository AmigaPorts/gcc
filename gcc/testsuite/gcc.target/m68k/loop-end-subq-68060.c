/* On the 68060 a predicted dbra takes a clock of its own and does not
   pair; subq pairs with the instruction before it and the predicted branch
   folds onto it (M68060UM Table 10-17).  Tuned for the 68060 at -O2, a
   counted loop ends with subq and a branch.  */
/* { dg-do compile } */
/* { dg-options "-O2 -m68060 -fomit-frame-pointer" } */

void
copy (char *d, const char *s, unsigned long n)
{
  while (n--)
    *d++ = *s++;
}

void
add (short *d, const short *s, unsigned short n)
{
  while (n--)
    *d++ += *s++;
}

/* { dg-final { scan-assembler-not "dbra" } } */
/* { dg-final { scan-assembler-times {subq\.l #1,d[0-7]\n\tjcc} 1 } } */
/* { dg-final { scan-assembler-times {subq\.w #1,d[0-7]\n\tjcc} 1 } } */
