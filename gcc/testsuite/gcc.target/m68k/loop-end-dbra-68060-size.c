/* At -Os a loop with a 16-bit counter keeps dbra on the 68060 too: it is
   2 bytes smaller than subq and a branch.  */
/* { dg-do compile } */
/* { dg-options "-Os -m68060 -fomit-frame-pointer" } */

void
copy (char *d, const char *s, unsigned short n)
{
  while (n--)
    *d++ = *s++;
}

/* { dg-final { scan-assembler "dbra" } } */
