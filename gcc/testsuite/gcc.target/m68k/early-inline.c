/* At -O2 the early inliner takes callees much larger than its generic
   limit: on the 68k a call passes its arguments through memory and the
   callee saves its own registers.  -Os keeps the calls.  */
/* { dg-do compile } */
/* { dg-options "-O2" } */
/* { dg-final { scan-assembler-not "jsr|bsr" } } */

int
mix (const unsigned char *s, int len, int h)
{
  int i;
  for (i = 0; i < len; i++)
    {
      h = (h << 5) ^ (h >> 3) ^ s[i];
      if (h & 0x100)
	h += len * 3;
      else
	h -= i ^ 0x55;
      if (h & 0x2000)
	h ^= 0x1234;
      h += s[i] >> 2;
    }
  return h;
}

int
a (const unsigned char *s, int len)
{
  return mix (s, len, 1);
}

int
b (const unsigned char *s, int len)
{
  return mix (s, len, 7) + mix (s + 1, len - 1, 3);
}
