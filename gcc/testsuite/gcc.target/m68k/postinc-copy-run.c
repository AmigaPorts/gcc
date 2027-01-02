/* { dg-do run } */
/* { dg-options "-Og -fno-strict-aliasing" } */

/* Both sides of the copy use Q, but only one as the base of a constant
   address.  The increment of P, which is Q, must not go behind the copy.  */

#define N 4
#define NI __attribute__ ((noipa))

struct pair { int x[2]; };
struct rec { int first; struct pair a; struct pair b[4]; };

int stop_after;

NI int
stop (void)
{
  return stop_after-- == 0;
}

NI void
copy (int *p, int n, int i)
{
  do
    {
      int *q = p + 1;
      if (stop ())
	return;
      ((struct rec *) q)->a = ((struct rec *) q)->b[i];
      *p = 5;
      p = q;
    }
  while (--n);
}

/* The same with an int for each access.  */

NI void
copy_ints (volatile int *p, int n, int i)
{
  for (int k = 0; k < n; k++)
    {
      p[k + 2] = p[k + 4 + 2 * i];
      p[k + 3] = p[k + 5 + 2 * i];
      p[k] = 5;
    }
}

int a[N + 16], b[N + 16];

int
main (void)
{
  for (int i = 0; i < N + 16; i++)
    a[i] = b[i] = i * 3 + 1;
  stop_after = N;
  copy (a, N, 1);
  copy_ints (b, N, 1);
  for (int i = 0; i < N + 16; i++)
    if (a[i] != b[i])
      __builtin_abort ();
  return 0;
}
