/* { dg-do run } */
/* { dg-options "-O2" } */

/* The scratch and the result of adddi_lshrdi_63, and the scratch of
   *ashrdi_const32_mem, are written before the last use of the operands.  They
   must not get a register of the operands, such as the index I.  */

__attribute__ ((noipa)) long long
half (long long *p, int i)
{
  return p[i] / 2;
}

__attribute__ ((noipa)) long long
half_reg (int i, long long x)
{
  return x / 2;
}

__attribute__ ((noipa)) void
high_word (long long *p, int i, long long x)
{
  p[i] = x >> 32;
}

__attribute__ ((noipa, optimize ("Os"))) void
high_word_size (long long *p, int i, long long x)
{
  p[i] = x >> 32;
}

int
main (void)
{
  static const long long v[] = { 5, -5, 0x1234567800000009, -0x1234567800000009,
				 0xffffffff, -0x100000000 };
  static const long long halves[] = { 2, -2, 0x91a2b3c00000004,
				      -0x91a2b3c00000004, 0x7fffffff,
				      -0x80000000LL };
  static const int highs[] = { 0, -1, 0x12345678, -0x12345679, 0, -1 };
  static long long a[8];
  for (int i = 0; i < 6; i++)
    {
      a[i + 1] = v[i];
      if (half (a, i + 1) != halves[i] || half_reg (i, v[i]) != halves[i])
	__builtin_abort ();
      high_word (a, i + 1, v[i]);
      if (a[i + 1] != highs[i])
	__builtin_abort ();
      a[i + 1] = 0;
      high_word_size (a, i + 1, v[i]);
      if (a[i + 1] != highs[i])
	__builtin_abort ();
    }
  return 0;
}
