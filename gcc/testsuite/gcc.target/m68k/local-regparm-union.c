/* { dg-do run } */
/* { dg-skip-if "-mregparm has the same problem" { *-*-* } { "-mregparm*" "-msasregparm" } } */
/* { dg-options "-O2" } */

/* The callers pass an int * or a float, from the prototypes, but the functions
   take the first member of the union, a long.  Both must agree on where that
   is, whether the caller or the function is compiled first.  */

typedef union { long i; int *p; } U __attribute__ ((transparent_union));
typedef union { long l; float f; } V __attribute__ ((transparent_union));

int a[2] = {3, 4};
float b = 2.0f;
int r;

static int get (int *);
static int get2 (U);
static int getf (int, float);

int __attribute__ ((noinline, noclone))
test (int *p)
{
  return get (p) + get (p + 1);
}

/* The other way round: the prototype and the call have the union.  */

int __attribute__ ((noinline, noclone))
test2 (int *p)
{
  return get2 (p) + get2 (p + 1);
}

static int __attribute__ ((noinline, noclone))
get2 (int *p)
{
  r++;
  return *p;
}

static int __attribute__ ((noinline, noclone))
get (U u)
{
  r++;
  return *u.p;
}

static int __attribute__ ((noinline, noclone))
getf (int n, V v)
{
  r++;
  return n + (int) v.f;
}

int __attribute__ ((noinline, noclone))
testf (float f)
{
  return getf (10, f) + getf (20, f + 1);
}

int
main (void)
{
  if (test (a) != 7 || test2 (a) != 7 || testf (b) != 35 || r != 6)
    __builtin_abort ();
  return 0;
}
