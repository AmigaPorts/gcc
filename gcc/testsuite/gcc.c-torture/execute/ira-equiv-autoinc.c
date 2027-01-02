/* The subtraction loads CUR with an auto-increment of P.  IRA must not replace
   NEXT with its address there, because reload can do the increment first.  */

__attribute__ ((noipa)) void
in_place (int *p, int x, int n)
{
  do
    {
      int next = p[1];
      int cur = *p++;
      *p = x + (cur - next);
    }
  while (--n);
}

__attribute__ ((noipa)) void
copy (int *q, int *p, int n)
{
  do
    {
      int next = p[1];
      int cur = *p++;
      *q++ = cur - next;
    }
  while (--n);
}

int
main (void)
{
  static const int want_a[6] = { 1, -12, -305, -4298, -54291, -654284 };
  static const int want_b[5] = { -19, -280, -3700, -46000, -550000 };
  int a[6] = { 1, 20, 300, 4000, 50000, 600000 };
  int b[5];
  copy (b, a, 5);
  in_place (a, 7, 5);
  if (__builtin_memcmp (a, want_a, sizeof a)
      || __builtin_memcmp (b, want_b, sizeof b))
    __builtin_abort ();
  return 0;
}
