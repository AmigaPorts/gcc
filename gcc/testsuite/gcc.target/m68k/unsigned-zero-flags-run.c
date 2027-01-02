/* { dg-do run } */
/* { dg-options "-Og -ffixed-a2 -ffixed-a3 -ffixed-a4 -ffixed-a5 -ffixed-a6 -ffixed-d3 -ffixed-d4 -ffixed-d5 -ffixed-d6 -ffixed-d7" } */

/* ZERO is always 0, and the register allocator replaces it by that when it runs
   out of registers.  An unsigned comparison of the sum with 0 can't use the
   carry of the addition.  */

#define TEST(name, op)							\
__attribute__ ((noipa)) int						\
name (const unsigned short *p, unsigned short a, int n)			\
{									\
  unsigned int zero = (unsigned int) p[1] >> 26;			\
  int count = 0;							\
  while (n-- > 0)							\
    {									\
      a |= p[1];							\
      if ((unsigned short) (p[0] + a) op (unsigned short) zero)		\
	count++;							\
    }									\
  return count;								\
}

TEST (at_most, <=)
TEST (above, >)
TEST (below, <)
TEST (at_least, >=)

int
main (void)
{
  /* With A = 2, the sums are 0 with a carry, 2 with a carry, and 3.  */
  static const unsigned short p[][2] = { { 0xfffe, 2 }, { 0xfffe, 4 }, { 1, 2 } };
  for (int i = 0; i < 3; i++)
    if (at_most (p[i], i == 1 ? 0 : 2, 3) != (i == 0 ? 3 : 0)
	|| above (p[i], i == 1 ? 0 : 2, 3) != (i == 0 ? 0 : 3)
	|| below (p[i], 2, 3) != 0
	|| at_least (p[i], 2, 3) != 3)
      __builtin_abort ();
  return 0;
}
