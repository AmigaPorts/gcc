/* Every shift by a constant gives what one by a variable does.  */
/* { dg-do run } */
/* { dg-options "-O2 -fomit-frame-pointer" } */

volatile int count;

#define T(N)								\
  do									\
    {									\
      count = N;							\
      if ((x << N) != (x << count)					\
	  || (x >> N) != (x >> count)					\
	  || ((long) x >> N) != ((long) x >> count)			\
	  || (y << N) != (y << count)					\
	  || (y >> N) != (y >> count)					\
	  || ((y >> N) | (y << (64 - N)))				\
	     != ((y >> count) | (y << (64 - count))))			\
	__builtin_abort ();						\
    }									\
  while (0)

__attribute__ ((noipa)) void
check (unsigned long x, unsigned long long y)
{
  T (1); T (2); T (3); T (4); T (5); T (6); T (7); T (8);
  T (9); T (10); T (11); T (12); T (13); T (14); T (15); T (16);
  T (17); T (18); T (19); T (20); T (21); T (22); T (23); T (24);
  T (25); T (26); T (27); T (28); T (29); T (30); T (31);
}

int
main (void)
{
  static const unsigned long v[] =
    { 0, 1, 0x7fffffff, 0x80000000, 0xffffffff, 0x12345678, 0x87654321,
      0x0000ffff, 0xffff0000, 0xa5a55a5a, 0x00800100, 0xfeffff7f };
  int n = sizeof v / sizeof *v;

  for (int i = 0; i < n; i++)
    check (v[i], (unsigned long long) v[i] << 32 | v[n - 1 - i]);
  return 0;
}
