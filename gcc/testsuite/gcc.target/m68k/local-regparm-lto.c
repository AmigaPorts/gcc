/* { dg-do run } */
/* { dg-require-effective-target lto } */
/* { dg-options "-O2 -w -flto -flto-partition=1to1" } */
/* { dg-additional-sources "local-regparm-lto-1.c" } */

/* TEST and GET end up in different partitions, and only that of GET has the
   global register variable.  Both must agree on where the arguments are.  */

extern int get (int *p, int n);
extern void before (void), after (void);
extern volatile int zero;
int a = 1, r;

int __attribute__ ((noinline, noclone))
test (int *p, int n)
{
  r++;
  return get (p, n) + get (p, 1);
}

int
main (void)
{
  if (test (&a, 300) != 303)
    __builtin_abort ();
  if (zero)
    {
      before ();
      after ();
    }
  return 0;
}
