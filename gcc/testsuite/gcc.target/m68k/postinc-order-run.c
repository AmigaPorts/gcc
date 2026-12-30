/* { dg-do run } */
/* { dg-options "-Og -fwrapv" } */

/* The load of X moves behind other uses of the incremented P in the same
   block, so the increment can't go behind the load any more.  */

#define N 6
#define NI __attribute__ ((noipa))

NI int
between (unsigned p, int n, char *q)
{
  int sum = 0;
  do
    {
      int x = *(int *) p;
      unsigned next = p + 4;
      int t = next * 3;
      int y = x + t;
      if (*q++)
	*(int *) p = y;
      sum += t;
      p = next;
    }
  while (--n);
  return sum;
}

NI void
in_operation (unsigned p, int n, char *q)
{
  do
    {
      int x = *(int *) p;
      unsigned next = p + 4;
      int y = x + next;
      if (*q++)
	*(int *) p = y;
      p = next;
    }
  while (--n);
}

int a[N], b[N];
char c[N] = { 1, 0, 1, 1, 0, 1 };

int
main (void)
{
  int sum = 0;
  for (int i = 0; i < N; i++)
    {
      a[i] = b[i] = i + 1;
      sum += (unsigned) &a[i + 1] * 3;
    }
  if (between ((unsigned) a, N, c) != sum)
    __builtin_abort ();
  in_operation ((unsigned) b, N, c);
  for (int i = 0; i < N; i++)
    if (a[i] != i + 1 + (c[i] ? (int) ((unsigned) &a[i + 1] * 3) : 0)
	|| b[i] != i + 1 + (c[i] ? (int) (unsigned) &b[i + 1] : 0))
      __builtin_abort ();
  return 0;
}
