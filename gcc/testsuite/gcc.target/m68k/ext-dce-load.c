/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer" } */

/* Only the low byte of the sum counts, so neither the load of *R nor what
   it is added to needs an extension.  ext-dce used to take the destination
   of the extending load for a use of it, so that the register kept itself
   live around the loop.  */

typedef unsigned char uc;

void
f (uc *r, uc *e, uc *q, int b)
{
  do
    {
      int a = *q++, c = *q;
      if (c < a)
	a = b;
      a &= 0xff;
      a += *r;
      *r++ = (uc) a;
    }
  while (r < e);
}

/* { dg-final { scan-assembler {add\.?b \(?%?a[0-7]@?\)?,%?d[0-7]} } } */
