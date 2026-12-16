/* { dg-do run } */
/* { dg-skip-if "not supported" { *-*-* } { "-flto" } { "" } } */
/* { dg-additional-options "-mregparm -mregparm-stack-entry" } */

/* Call functions by both of their entries.  main() is one of them: the
   startup code passes argc and argv on the stack.  */

extern void abort (void);

#define STACK(NAME) __asm ("_" #NAME) __attribute__ ((stkparm))
#define NOIPA __attribute__ ((noipa))

struct s1 { char a; };
struct s2 { short a; };
struct s3 { char a[3]; };
struct s6 { short a[3]; };
struct s8 { long a, b; };
struct s12 { long a, b, c; };
struct s40 { long a[10]; };

/* TEST (NAME, RESULT, (PARAMS), EXPR, (ARGS)) defines NAME and calls it
   both ways with ARGS: EXPR must be 1.  */
#define TEST(NAME, PARAMS, EXPR, ARGS)					\
NOIPA int NAME PARAMS { return EXPR; }					\
extern int stack_##NAME PARAMS STACK (NAME);				\
static void								\
test_##NAME (void)							\
{									\
  if (NAME ARGS != 1 || stack_##NAME ARGS != 1)				\
    abort ();								\
  /* Again, with the caller's arguments at another depth.  */		\
  if (stack_##NAME ARGS + stack_##NAME ARGS != 2)			\
    abort ();								\
}

static long v[2] = { 7, 8 };

TEST (longs, (long a, long b, long c, long d, long e, long f),
      a == 1 && b == 2 && c == 3 && d == 4 && e == 5 && f == 6,
      (1, 2, 3, 4, 5, 6))
TEST (mixed, (long *p, long a, long *q, long b, long *r, long c),
      *p == 7 && a == 1 && *q == 8 && b == 2 && *r == 7 && c == 3,
      (v, 1, v + 1, 2, v, 3))
TEST (narrow, (char a, short b, unsigned char c, unsigned short d, _Bool e),
      a == -1 && b == -2 && c == 255 && d == 65535 && e,
      (-1, -2, 255, 65535, 5))
TEST (wide, (long a, long long b, long c, long long d),
      a == 1 && b == -2 && c == 3 && d == 0x400000005LL,
      (1, -2, 3, 0x400000005LL))
TEST (floats, (float a, double b, float c, double d, long e, float f),
      a == 1.5f && b == 2.5 && c == 3.5f && d == 4.5 && e == 5 && f == 6.5f,
      (1.5f, 2.5, 3.5f, 4.5, 5, 6.5f))
TEST (longdoubles, (long double a, long b, long double c, long double d),
      a == 1.5L && b == 2 && c == 3.5L && d == 4.5L,
      (1.5L, 2, 3.5L, 4.5L))
TEST (complexes, (_Complex float a, long b, _Complex double c),
      __real__ a == 1 && __imag__ a == 2 && b == 3 && __real__ c == 4
      && __imag__ c == 5,
      (1 + 2i, 3, 4 + 5i))
TEST (structs, (struct s1 a, struct s2 b, struct s3 c, long d, struct s6 e),
      a.a == 1 && b.a == 2 && c.a[0] == 3 && c.a[2] == 5 && d == 6
      && e.a[0] == 7 && e.a[2] == 9,
      ((struct s1) { 1 }, (struct s2) { 2 }, (struct s3) { { 3, 4, 5 } }, 6,
       (struct s6) { { 7, 8, 9 } }))
TEST (bigstruct, (long a, struct s40 b, long c, struct s8 d, long e),
      a == 1 && b.a[0] == 2 && b.a[9] == 3 && c == 4 && d.a == 5 && d.b == 6
      && e == 7,
      (1, (struct s40) { { [0] = 2, [9] = 3 } }, 4, (struct s8) { 5, 6 }, 7))
/* Passed as its first field, a pointer.  */
typedef union { long *p; short *s; } either __attribute__ ((transparent_union));
TEST (transparent, (either a, long b), *a.p == 7 && b == 2, (v, 2))
TEST (named, (long a, long b __asm ("d2"), long c, long d __asm ("a0"), long e),
      a == 1 && b == 2 && c == 3 && d == 4 && e == 5, (1, 2, 3, 4, 5))

/* Returned in memory: the caller passes the address in a1 either way.  */
NOIPA struct s12
in_memory (long a, long *p, long *q)
{
  return (struct s12) { a, *p, *q };
}
extern struct s12 stack_in_memory (long, long *, long *) STACK (in_memory);

int
main (int argc, char **argv)
{
  if (argc != 1 || !argv || !argv[0] || argv[1])
    abort ();
  test_longs ();
  test_mixed ();
  test_narrow ();
  test_wide ();
  test_floats ();
  test_longdoubles ();
  test_complexes ();
  test_structs ();
  test_bigstruct ();
  test_transparent ();
  test_named ();
  struct s12 r = in_memory (1, v, v + 1), s = stack_in_memory (1, v, v + 1);
  if (r.a != 1 || r.b != 7 || r.c != 8 || s.a != 1 || s.b != 7 || s.c != 8)
    abort ();
  return 0;
}
