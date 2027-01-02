/* { dg-do run } */
/* { dg-options "-O2" } */

/* X is loaded in every iteration, but only modified and stored in some.  If
   the load moves to the modification, the increment of P must not follow it
   into the conditional block.  */

#define NI __attribute__ ((noipa))

NI void
add_if (int *p, int k, int n, char *q)
{
  do
    {
      int x = *p;
      if (__builtin_expect_with_probability (*q++ != 0, 1, 1.0))
	*p = x + k;
      p++;
    }
  while (--n);
}

int a[6] = { 1, 2, 3, 4, 5, 6 };
char c[6] = { 1, 0, 1, 0, 0, 1 };

int
main (void)
{
  add_if (a, 10, 6, c);
  for (int i = 0; i < 6; i++)
    if (a[i] != i + 1 + (c[i] ? 10 : 0))
      __builtin_abort ();
  return 0;
}
