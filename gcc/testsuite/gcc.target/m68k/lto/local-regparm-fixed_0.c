/* { dg-lto-do run } */
/* { dg-skip-if "arguments are in registers" { *-*-* } { "-mregparm*" "-msasregparm" } } */
/* { dg-lto-options { { -O2 -flto } { -O2 -flto -flto-partition=max } } } */
/* { dg-extra-ld-options "-ffixed-a0" } */

/* Only the link fixes a0.  GET must not take P there then, so it finds its
   arguments behind the return address.  */

int a = 1;
volatile int v;

static int __attribute__ ((noinline, noclone))
get (int *p, int n)
{
  char *args = (char *) __builtin_frame_address (0) + 8;
  v++;
  return *(int **) args == p && *(int *) (args + sizeof (p)) == n;
}

int
main (void)
{
  if (!get (&a, 300) || !get (&a + v, 1))
    __builtin_abort ();
  return 0;
}
