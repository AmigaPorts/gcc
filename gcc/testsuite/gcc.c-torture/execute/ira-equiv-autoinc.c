/* The subtraction loads CUR with an auto-increment of P.  IRA must not replace
   NEXT with its address there, because reload can do the increment first.  */

__attribute__ ((noipa)) void
differences (int *p, int x, int n)
{
  do
    {
      int next = p[1];
      int cur = *p++;
      *p = x + (cur - next);
    }
  while (--n);
}

/* The same with the increment in front of the store in the source.  */

__attribute__ ((noipa)) void
differences_2 (int *p, int x, int n)
{
  do
    {
      ++p;
      int t = *p;
      *p = (p[-1] + x) - t;
    }
  while (--n);
}

static const int want[6] = { 1, -12, -305, -4298, -54291, -654284 };

int
main (void)
{
  int a[6] = { 1, 20, 300, 4000, 50000, 600000 };
  int b[6] = { 1, 20, 300, 4000, 50000, 600000 };
  differences (a, 7, 5);
  differences_2 (b, 7, 5);
  for (int i = 0; i < 6; i++)
    if (a[i] != want[i] || b[i] != want[i])
      __builtin_abort ();
  return 0;
}
