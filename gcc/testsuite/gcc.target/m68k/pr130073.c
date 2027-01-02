/* PR target/130073 */
/* { dg-do run } */
/* { dg-options "-O0" } */

/* cbranchdi4_insn clears its SImode scratch before it reads the DImode
   value it compares with zero, so the two must not share a register.  */

struct s { int code; long long val; };

__attribute__ ((noipa)) int
classify (struct s *p)
{
  if (p->val > 0 && p->val <= 8)
    return 1;
  if (p->val < 0 && p->val >= -8)
    return 2;
  return 0;
}

int
main (void)
{
  static const long long v[] = { -32, -8, -1, 0, 1, 8, 9, 32,
				 -0x100000000LL, 0x100000004LL };
  static const int e[] = { 0, 2, 2, 0, 1, 1, 0, 0, 0, 0 };
  for (unsigned i = 0; i < sizeof v / sizeof v[0]; i++)
    {
      struct s x = { 0, v[i] };
      if (classify (&x) != e[i])
	__builtin_abort ();
    }
  return 0;
}
