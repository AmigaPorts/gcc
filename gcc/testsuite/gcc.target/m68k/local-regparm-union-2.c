/* { dg-do run } */
/* { dg-skip-if "-mregparm has the same problem" { *-*-* } { "-mregparm*" "-msasregparm" } } */
/* { dg-options "-O2 -w -std=gnu17" } */

/* The type at a call and that of the function can differ in more ways than in
   local-regparm-union.c: by a union without a name, by a cast, and by an alias
   with another declaration.  */

typedef union { long i; int *p; } U __attribute__ ((transparent_union));
struct bytes { char c[4]; };

int a[2] = {3, 4};
int r;

static int unnamed (int *);
static int unnamed_bytes (struct bytes);

int __attribute__ ((noinline, noclone))
test_unnamed (int *p, struct bytes b)
{
  return unnamed (p) + unnamed (p + 1) + unnamed_bytes (b);
}

static int __attribute__ ((noinline, noclone))
unnamed (union { long i; int *p; } u)
{
  r++;
  return *u.p;
}

static int __attribute__ ((noinline, noclone))
unnamed_bytes (union { long l; struct bytes b; } u)
{
  r++;
  return u.b.c[3];
}

static int __attribute__ ((noinline, noclone))
cast (int *p, int n)
{
  r++;
  return *p + n;
}

int __attribute__ ((noinline, noclone))
test_cast (int *p)
{
  return ((int (*) (U, int)) cast) (p, 10);
}

static int __attribute__ ((noinline, noclone))
target (int *p)
{
  r++;
  return *p;
}

static int other (U) __attribute__ ((alias ("target")));

int __attribute__ ((noinline, noclone))
test_alias (int *p)
{
  return other (p) + target (p + 1);
}

int
main (void)
{
  struct bytes b = { { 1, 2, 3, 5 } };
  if (test_unnamed (a, b) != 12
      || test_cast (a) != 13
      || test_alias (a) != 7
      || r != 6)
    __builtin_abort ();
  return 0;
}
