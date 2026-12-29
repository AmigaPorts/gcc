/* { dg-do run } */
/* { dg-options "-O2 -std=gnu17" } */

/* Functions that take their arguments in registers because only this file
   calls them, and others that must not, because of their type or because
   their address is known elsewhere.  */

#include <stdarg.h>

#define NI __attribute__ ((noinline, noclone))

struct pair { int a, b; };
struct big { int a[5]; };

volatile int v = 1;

static NI long long
mixed (char c, long long d, short *p, int i)
{
  v += c;
  return d * i + *p + c;
}

static NI struct big
ret_big (int a, struct pair p, int *q)
{
  struct big b = { { a, p.a, p.b, *q, v } };
  return b;
}

static NI double
dbl (double d, float f, int i)
{
  v++;
  return d * i + f;
}

static NI int
sum (int n, ...)
{
  va_list ap;
  int s = 0;
  va_start (ap, n);
  while (n--)
    s += va_arg (ap, int);
  va_end (ap);
  return s;
}

static NI int
by_address (int a, int b)
{
  v++;
  return a - b;
}

int (*volatile fp) (int, int) = by_address;

static NI int
old_style (a, b)
     int a;
     char b;
{
  v++;
  return a * b;
}

static NI int
tail (int a, int b, int c, int d, int e)
{
  if (a == 0)
    return b + 2 * c + 3 * d + 4 * e + v - v;
  return tail (a - 1, c, b, e, d);
}

static NI int
rec (int a, int b)
{
  return a <= 0 ? b : rec (a - 1, b + 1) + rec (a - 2, b);
}

NI int
nested (int k)
{
  int NI
  inner (int a, int b)
  {
    v++;
    return a * k + b;
  }
  return inner (3, 4) + inner (5, 6);
}

int
main (void)
{
  short s = 7;
  int i = 9;
  struct pair p = { 2, 3 };
  if (mixed (-2, 5000000000LL, &s, 3) != 15000000005LL)
    __builtin_abort ();
  struct big b = ret_big (1, p, &i);
  if (b.a[0] != 1 || b.a[1] != 2 || b.a[2] != 3 || b.a[3] != 9
      || b.a[4] != -1)
    __builtin_abort ();
  if (dbl (1.5, 0.25f, 4) != 6.25)
    __builtin_abort ();
  if (sum (3, 10, 20, 30) != 60)
    __builtin_abort ();
  if (fp (9, 4) != 5 || by_address (4, 9) != -5)
    __builtin_abort ();
  if (old_style (6, 7) != 42)
    __builtin_abort ();
  if (tail (3, 1, 2, 3, 4) != 2 + 2 + 12 + 12)
    __builtin_abort ();
  if (rec (4, 0) != 15)
    __builtin_abort ();
  if (nested (10) != 90)
    __builtin_abort ();
  return 0;
}
