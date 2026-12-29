/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer" } */

/* The increment goes behind the last access, and the load to the addition,
   so that each loop has one instruction that modifies *P and steps P.  */

void
across_blocks (int *p, int *v, int n)
{
  for (int i = 0; i < n; i++)
    p[i] += v[i] * 7 / 16;
}

void
xor_bytes (unsigned char *p, unsigned char *v, int n)
{
  while (n--)
    *p++ ^= *v++;
}

/* The increment is behind the way out of the loop.  */

unsigned
early_exit (unsigned char *d, unsigned char *s, unsigned n, unsigned max)
{
  unsigned sum = 0;
  for (unsigned i = 0; i < n; i++, d++)
    {
      unsigned char v = *s++ - 3;
      *d = v;
      sum += v < 128 ? v : 256 - v;
      if (sum > max)
	break;
    }
  return sum;
}

/* The absolute value becomes a jump, so the increment of V must not go behind
   it.  */

void
add_abs (int *p, int *v, short n)
{
  do
    {
      int x = *v++;
      if (x < 0)
	x = -x;
      *p++ += x;
    }
  while (--n);
}

/* { dg-final { scan-assembler-not {addq\.?l #[14],%?a[0-7]} } } */
/* { dg-final { scan-assembler {add\.?l %?d[0-7],\(?%?a[0-7]@?\)?\+} } } */
/* { dg-final { scan-assembler {eor\.?b %?d[0-7],\(?%?a[0-7]@?\)?\+} } } */
/* { dg-final { scan-assembler {move\.?b %?d[0-7],\(?%?a[0-7]@?\)?\+} } } */
