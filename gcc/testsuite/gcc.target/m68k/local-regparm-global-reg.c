/* { dg-do run } */
/* { dg-skip-if "arguments are in registers" { *-*-* } { "-mregparm*" "-msasregparm" } } */
/* { dg-options "-O2 -w" } */

/* A global register variable lives in a0, so GET must not take P there.  The
   variable is declared behind the functions that pass arguments, which must
   make no difference.  */

int a = 1, b = 20, r;

static int get (int *p, int n);

void __attribute__ ((noinline, noclone))
test (int *p, int n)
{
  r = get (p, n);
}

register int *gp asm ("a0");

static int __attribute__ ((noinline, noclone))
get (int *p, int n)
{
  return *p + *gp + n;
}

int
main (void)
{
  int *q = &a;
  __asm__ volatile ("" : "+r" (q));
  gp = &b;
  test (q, 300);
  if (r != 321)
    __builtin_abort ();
  return 0;
}
