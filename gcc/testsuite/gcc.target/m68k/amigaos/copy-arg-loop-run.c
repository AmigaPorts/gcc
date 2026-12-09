/* Structs passed by value are copied to the stack with m68k_block_copy_loop.
   Check every byte in the callee, for sizes with and without single moves
   behind the loop, and for a byte aligned struct.  */
/* { dg-do run } */
/* { dg-options "-fomit-frame-pointer" } */

extern void abort (void);

struct l24 { long a[24]; };
struct l25 { long a[25]; short b; char c; };
struct c97 { char a[97]; };
struct c300 { char a[300]; };

#define CHECK(T, N)							\
  __attribute__ ((noipa)) void						\
  check_##T (int before, struct T s, int after)				\
  {									\
    unsigned char *p = (unsigned char *) &s;				\
    unsigned i;								\
    if (before != 0x1234 || after != 0x5678)				\
      abort ();								\
    for (i = 0; i < sizeof s; i++)					\
      if (p[i] != (unsigned char) (i * 7 + N))				\
	abort ();							\
  }									\
  __attribute__ ((noipa)) void						\
  pass_##T (struct T *s)						\
  {									\
    check_##T (0x1234, *s, 0x5678);					\
  }									\
  struct T v_##T;							\
  __attribute__ ((noipa)) void						\
  test_##T (void)							\
  {									\
    unsigned char *p = (unsigned char *) &v_##T;			\
    unsigned i;								\
    for (i = 0; i < sizeof v_##T; i++)					\
      p[i] = i * 7 + N;							\
    pass_##T (&v_##T);							\
  }

CHECK (l24, 1)
CHECK (l25, 2)
CHECK (c97, 3)
CHECK (c300, 4)

int
main (void)
{
  test_l24 ();
  test_l25 ();
  test_c97 ();
  test_c300 ();
  return 0;
}
