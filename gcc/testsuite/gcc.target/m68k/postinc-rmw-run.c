/* { dg-do run } */
/* { dg-options "-O2 -g" } */

/* Check loops where the increment of a pointer can or must not move: uses
   of it on the way out, in only one branch, on both sides of the access,
   and stores that alias the load.  */

#define N 9
#define NI __attribute__ ((noipa))

NI int *
find (int *p, int lim)
{
  while (1)
    {
      *p += 1;
      if (*p > lim)
	return p;
      p++;
    }
}

NI int *
find_next (int *p, int lim)
{
  while (*p++ < lim)
    p[-1] = p[0];
  return p;
}

NI void
diffuse (int *p, int *e, int *v, int n)
{
  for (int i = 0; i < n; i++)
    {
      int x = v[i];
      p[i] += x * 7 / 16;
      if (x & 1)
	e[i + 1] -= p[i];
      e[i] += x * 5 / 16;
      e[i + 2] += x / 16;
    }
}

NI int
alias (int *p, int *q, int n)
{
  int s = 0;
  while (n--)
    {
      int t = *p;
      *q = n;
      *p = t + 5;
      s += *q++ + p[1];
      p++;
    }
  return s;
}

NI unsigned
bytes (unsigned char *p, unsigned char *q, int n)
{
  unsigned char *start = p;
  do
    {
      if (*q == 3)
	{
	  q++;
	  continue;
	}
      *p = *p - *q++;
      if (p[0] == 77)
	break;
      p++;
    }
  while (--n);
  return p - start;
}

NI void
add_abs (int *p, int *v, short n)
{
  do
    {
      int x = *v++;
      if (x < 0)
	x = -x;
      *p++ += x;
    }
  while (--n);
}

int
main (void)
{
  int a[N + 3], b[N + 3], v[N];
  for (int i = 0; i < N + 3; i++)
    a[i] = i * 3, b[i] = 100 - i;
  for (int i = 0; i < N; i++)
    v[i] = (i - 4) * 37;

  if (find (a, 12) != a + 4 || a[0] != 1 || a[4] != 13 || a[5] != 15)
    __builtin_abort ();
  if (find_next (a, 15) != a + 6 || a[0] != 4 || a[4] != 15 || a[5] != 15)
    __builtin_abort ();

  int c[N], d[N + 3];
  for (int i = 0; i < N; i++)
    c[i] = a[i];
  for (int i = 0; i < N + 3; i++)
    d[i] = b[i];
  for (volatile int i = 0; i < N; i++)
    {
      volatile int x = v[i];
      c[i] = c[i] + x * 7 / 16;
      if (x & 1)
	d[i + 1] = d[i + 1] - c[i];
      d[i] = d[i] + x * 5 / 16;
      d[i + 2] = d[i + 2] + x / 16;
    }
  diffuse (a, b, v, N);
  for (int i = 0; i < N; i++)
    if (a[i] != c[i])
      __builtin_abort ();
  for (int i = 0; i < N + 3; i++)
    if (b[i] != d[i])
      __builtin_abort ();

  int m[6] = { 1, 2, 3, 4, 5, 6 };
  /* Q is one ahead of P: 6; 3 and 7; ...  */
  if (alias (m, m + 1, 4) != (3 + 3) + (2 + 2) + (1 + 1) + (0 + 0)
      || m[0] != 6 || m[1] != 8 || m[2] != 7 || m[3] != 6 || m[4] != 0)
    __builtin_abort ();

  unsigned char x[5] = { 10, 20, 80, 40, 50 }, y[5] = { 1, 3, 2, 3, 9 };
  if (bytes (x, y, 5) != 3 || x[0] != 9 || x[1] != 18 || x[2] != 71
      || x[3] != 40)
    __builtin_abort ();

  int g[5] = { 1, 2, 3, 4, 5 }, h[5] = { -10, 20, 0, -40, 50 };
  add_abs (g, h, 4);
  if (g[0] != 11 || g[1] != 22 || g[2] != 3 || g[3] != 44 || g[4] != 5
      || h[0] != -10 || h[3] != -40)
    __builtin_abort ();
  return 0;
}
