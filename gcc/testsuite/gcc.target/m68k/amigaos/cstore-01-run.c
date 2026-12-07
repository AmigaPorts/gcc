/* A comparison as a value, 0 or 1, for every ordering, signed and
   unsigned, of longs, words and bytes, of registers, memory and
   constants.  */
/* { dg-do run } */
/* { dg-options "-O2 -fomit-frame-pointer" } */

extern void abort (void);
#define NI __attribute__ ((noipa))

#define OPS(T, N)							\
  NI int lt_##N (T a, T b) { return a < b; }				\
  NI int le_##N (T a, T b) { return a <= b; }				\
  NI int gt_##N (T a, T b) { return a > b; }				\
  NI int ge_##N (T a, T b) { return a >= b; }				\
  NI int eq_##N (T a, T b) { return a == b; }				\
  NI int ne_##N (T a, T b) { return a != b; }				\
  NI int ltm_##N (const T *a, T b) { return *a < b; }			\
  NI int nz_##N (T a) { return !!a; }					\
  NI int z_##N (T a) { return !a; }					\
  NI int lt7_##N (T a) { return a < 7; }				\
  NI int sum_##N (T a, T b, int c) { return (a < b) + c; }		\
  NI void check_##N (T a, T b)						\
  {									\
    if (lt_##N (a, b) != (a < b) || le_##N (a, b) != (a <= b)		\
	|| gt_##N (a, b) != (a > b) || ge_##N (a, b) != (a >= b)	\
	|| eq_##N (a, b) != (a == b) || ne_##N (a, b) != (a != b)	\
	|| ltm_##N (&a, b) != (a < b) || nz_##N (a) != (a != 0)	\
	|| z_##N (a) != (a == 0) || lt7_##N (a) != (a < 7)		\
	|| sum_##N (a, b, 41) != 41 + (a < b))				\
      abort ();								\
    if ((lt_##N (a, b) | le_##N (a, b) | nz_##N (a)) & ~1)		\
      abort ();								\
  }

OPS (long, sl)
OPS (unsigned long, ul)
OPS (short, sw)
OPS (unsigned short, uw)
OPS (signed char, sb)
OPS (unsigned char, ub)

volatile long v[] = { 0, 1, -1, 7, 6, 8, 127, 128, -128, 255, 256, 32767,
		      -32768, 65535, 65536, 0x7fffffff, -0x7fffffff - 1 };

int
main (void)
{
  for (unsigned i = 0; i < sizeof v / sizeof v[0]; i++)
    for (unsigned j = 0; j < sizeof v / sizeof v[0]; j++)
      {
	long a = v[i], b = v[j];
	check_sl (a, b);
	check_ul (a, b);
	check_sw (a, b);
	check_uw (a, b);
	check_sb (a, b);
	check_ub (a, b);
      }
  return 0;
}
