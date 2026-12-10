/* Tuned for the 68040, a counted loop keeps dbra.  */
/* { dg-do compile } */
/* { dg-options "-O2 -m68040 -fomit-frame-pointer" } */

void
copy (char *d, const char *s, unsigned long n)
{
  while (n--)
    *d++ = *s++;
}

/* { dg-final { scan-assembler "dbra" } } */
