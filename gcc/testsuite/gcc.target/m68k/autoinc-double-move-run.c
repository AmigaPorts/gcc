/* { dg-do run } */
/* { dg-options "-O1 -fno-ivopts -save-temps" } */
/* { dg-additional-options "-m68000" { target classic_m68k } } */
/* { dg-skip-if "a long double is a double with -m68000" { *-*-netbsd* } } */

/* Each copy is one insn with two moves, or three for a long double, as there
   is no FPU.  In up and down the destination is (p)+ or -(p) and the source
   is N(p), and every move changes P, so all of them need the same offset.  In
   other only Q changes, so each of them needs its own.  */

/* The run is the real check.  The scans make sure that up and down still have
   such moves; if a later GCC stops doing that, find loops that do.  */
/* { dg-final { scan-assembler-times {move\.l 8\(%?(a[01])\),\(%?\1\)\+} 4 { target classic_m68k } } } */
/* { dg-final { scan-assembler-times {move\.l 12\(%?(a[01])\),\(%?\1\)\+} 3 { target classic_m68k } } } */
/* { dg-final { scan-assembler-times {move\.l -12\(%?(a[01])\),-\(%?\1\)} 4 { target classic_m68k } } } */
/* { dg-final { scan-assembler-times {move\.l -16\(%?(a[01])\),-\(%?\1\)} 3 { target classic_m68k } } } */

#define N 4
#define V(TYPE, I) ((TYPE) (0x123456789abcdLL * (I)))

#define COPY(TYPE, NAME)						\
__attribute__ ((noipa)) void						\
NAME##_up (TYPE *p, int n)						\
{									\
  do									\
    {									\
      TYPE next = p[1];							\
      p++;								\
      p[-1] = next;							\
    }									\
  while (--n);								\
}									\
									\
__attribute__ ((noipa)) void						\
NAME##_down (TYPE *p, int n)						\
{									\
  do									\
    {									\
      TYPE next = p[-2];						\
      p--;								\
      *p = next;							\
    }									\
  while (--n);								\
}									\
									\
__attribute__ ((noipa)) void						\
NAME##_other (TYPE *q, TYPE *p, int n)					\
{									\
  do									\
    {									\
      TYPE next = p[1];							\
      q++;								\
      q[-1] = next;							\
    }									\
  while (--n);								\
}									\
									\
TYPE NAME##_a[] = { V (TYPE, 1), V (TYPE, 2), V (TYPE, 3), V (TYPE, 4),	\
		    V (TYPE, 5) };					\
TYPE NAME##_b[] = { V (TYPE, 1), V (TYPE, 2), V (TYPE, 3), V (TYPE, 4),	\
		    V (TYPE, 5) };					\
TYPE NAME##_c[N];							\
const TYPE NAME##_want_a[] = { V (TYPE, 2), V (TYPE, 3), V (TYPE, 4),	\
			       V (TYPE, 5), V (TYPE, 5) };		\
const TYPE NAME##_want_b[] = { V (TYPE, 1), V (TYPE, 1), V (TYPE, 2),	\
			       V (TYPE, 3), V (TYPE, 4) };		\
const TYPE NAME##_want_c[] = { V (TYPE, 2), V (TYPE, 2), V (TYPE, 2),	\
			       V (TYPE, 2) };				\
									\
void									\
NAME##_test (void)							\
{									\
  NAME##_other (NAME##_c, NAME##_a, N);					\
  NAME##_up (NAME##_a, N);						\
  NAME##_down (NAME##_b + N + 1, N);					\
  if (__builtin_memcmp (NAME##_a, NAME##_want_a, sizeof NAME##_a)	\
      || __builtin_memcmp (NAME##_b, NAME##_want_b, sizeof NAME##_b)	\
      || __builtin_memcmp (NAME##_c, NAME##_want_c, sizeof NAME##_c))	\
    __builtin_abort ();							\
}

COPY (long long, ll)
COPY (double, d)
COPY (long double, ld)

int
main (void)
{
  ll_test ();
  d_test ();
  ld_test ();
  return 0;
}
