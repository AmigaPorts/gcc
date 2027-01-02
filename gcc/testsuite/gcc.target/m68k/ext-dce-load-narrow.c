/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer" } */

/* Only the low byte or word of the values from memory counts, so there is
   no need to clear the register before the load or to extend it after.  */

typedef unsigned char uc;
typedef unsigned short us;

void
bytes (uc *r, uc *p, uc *q)
{
  int a = *p, b = *q;
  a = a * 3 + b;
  r[0] = a;
  r[1] = a ^ b;
}

void
words (us *r, us *p, unsigned x)
{
  unsigned a = *p;
  a = (a << 2) + x;
  r[0] = a;
  r[1] = a + 1;
}

/* { dg-final { scan-assembler-not {moveq #0} } } */
/* { dg-final { scan-assembler-not {clr\.[wl]} } } */
/* { dg-final { scan-assembler-not {and\.[wl]} } } */
