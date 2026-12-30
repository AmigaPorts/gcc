/* A test of a shifted value, which can use the flags of the shift.  */
/* { dg-do run } */
/* { dg-options "-O2 -fomit-frame-pointer" } */

volatile int count;
int calls;

__attribute__ ((noipa)) void
g (void)
{
  calls++;
}

#define F(N)								\
  __attribute__ ((noipa)) long						\
  a##N (long x) { x >>= N; if (x) g (); return x; }			\
  __attribute__ ((noipa)) long						\
  s##N (long x) { x >>= N; if (x <= 0) g (); return x; }		\
  __attribute__ ((noipa)) unsigned long					\
  r##N (unsigned long x) { x >>= N; if (x) g (); return x; }		\
  __attribute__ ((noipa)) unsigned long					\
  l##N (unsigned long x) { x <<= N; if (x) g (); return x; }

F (11)
F (12)
F (13)
F (14)
F (15)
F (25)
F (26)
F (27)
F (28)
F (29)
F (30)
F (31)

/* CALL gives VALUE, and calls g if COND.  */
#define E(CALL, VALUE, COND)						\
  (calls = 0, (CALL) != (VALUE) || calls != (COND))

#define C(N)								\
  do									\
    {									\
      count = N;							\
      long a = (long) x >> count;					\
      unsigned long r = x >> count, l = x << count;			\
      if (E (a##N (x), a, a != 0) || E (s##N (x), a, a <= 0)		\
	  || E (r##N (x), r, r != 0) || E (l##N (x), l, l != 0))	\
	__builtin_abort ();						\
    }									\
  while (0)

int
main (void)
{
  static const unsigned long v[] =
    { 0, 1, 0x8000, 0x10000, 0x20000, 0x7fffffff, 0x80000000, 0xffffffff,
      0x12345678, 0x87654321, 0x0000ffff, 0xffff0000, 0x00100000, 0x1000,
      0x40000000, 0x01000000, 0x02000000, 0x3fff, 0x4000, 0x7ffff };

  for (int i = 0; i < (int) (sizeof v / sizeof *v); i++)
    {
      unsigned long x = v[i];
      C (11);
      C (12);
      C (13);
      C (14);
      C (15);
      C (25);
      C (26);
      C (27);
      C (28);
      C (29);
      C (30);
      C (31);
    }
  return 0;
}
