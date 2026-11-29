/* { dg-do compile } */
/* { dg-options "-O2 -fno-reorder-blocks -mbranch-layout=emu68" } */

/* A forward branch that is likely taken becomes the inverse branch around
   an unconditional jump.  */

extern void h (int);

void
skip (int a)
{
  if (__builtin_expect (a != 0, 0))
    h (1);
  h (2);
}

/* { dg-final { scan-assembler {\tjne (\.?L[0-9]+)\n\tjra \.?L[0-9]+\n\1:} } } */
