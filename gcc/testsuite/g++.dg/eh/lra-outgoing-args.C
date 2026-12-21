/* Unwind through functions that keep the stack pointer as the base
   across throwing calls with pushed arguments, at different depths of
   outgoing arguments, with rethrow and destructors.  */
/* { dg-do run } */
/* { dg-options "-O2 -fomit-frame-pointer -fexceptions -fno-shrink-wrap-separate -fdump-rtl-reload-details" } */
/* { dg-additional-options "-mno-accumulate-outgoing-args" { target ia32 } } */
/* { dg-final { scan-rtl-dump "Outgoing arguments at call" "reload" { target { m68k*-*-* || ia32 } } } } */

/* Check the frame-to-stack elimination in middle itself.  A later
   rejection in any block would leave a negative entry in its table.
   The frame register is 13 on AmigaOS, 14 on other m68k and 19 on
   ia32.  Stop at the next double semicolon in the dump.  */
/* { dg-final { scan-rtl-dump {;; Function middle ([^;]|;[^;])*Can eliminate (1[34] to 15|19 to 7) } "reload" { target { m68k*-*-* || ia32 } } } } */
/* { dg-final { scan-rtl-dump-not {;; Function middle ([^;]|;[^;])*Can't eliminate (1[34] to 15|19 to 7) } "reload" { target { m68k*-*-* || ia32 } } } } */

static int live, destroyed, seen;
struct guard
{
  int tag;
  guard (int n) : tag (n)
  {
    if (++live != tag)
      __builtin_abort ();
  }
  ~guard ()
  {
    if (live-- != tag)
      __builtin_abort ();
    ++destroyed;
  }
};

__attribute__ ((noipa)) int
leaf (int n, int a, int b, int c, int d, int e, int f, int g)
{
  guard h (3);
  if (a + b + c + d + e + f + g != 28)
    __builtin_abort ();
  if (n & 1)
    throw n;
  return n + 28;
}

__attribute__ ((noipa)) int
small (int n)
{
  guard h (3);
  if (n & 1)
    throw n;
  return n + 28;
}

__attribute__ ((noipa)) int
middle (int n, int bias,
	volatile int *p0,
	volatile int *p1,
	volatile int *p2,
	volatile int *p3,
	volatile int *p4,
	volatile int *p5)
{
  guard h (2);
  volatile int save[9];
  for (int i = 0; i < 9; ++i)
    save[i] = i + bias;
  int sum = 0;
  for (int i = 0; i < n; ++i)
    sum += *p0++ + *p1++ + *p2++ + *p3++ + *p4++ + *p5++;
  if (sum != 0)
    __builtin_abort ();
  int result;
  try
    {
      if (n & 2)
	result = small (n);
      else
	result = leaf (n, 1, 2, 3, 4, 5, 6, 7);
    }
  catch (int x)
    {
      if (live != 2 || x != n || save[5] != bias + 5)
	__builtin_abort ();
      ++seen;
      if (n & 4)
	throw;
      result = x + 28;
    }
  return result + save[n % 9];
}

__attribute__ ((noipa)) int
outer (int n)
{
  guard h (1);
  static volatile int data[200];
  volatile int base = 71;
  try
    {
      return middle (n, base, data, data, data, data, data, data);
    }
  catch (int x)
    {
      if (live != 1 || x != n || base != 71)
	__builtin_abort ();
      ++seen;
      return x + 28 + base + x % 9;
    }
}

int
main ()
{
  for (int n = 0; n < 200; ++n)
    if (outer (n) != n + 99 + n % 9 || live || destroyed != (n + 1) * 3)
      __builtin_abort ();
  if (seen != 150)
    __builtin_abort ();
}
