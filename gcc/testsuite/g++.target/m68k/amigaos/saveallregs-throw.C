// { dg-do run }
// An exception thrown through a saveallregs function restores only the
// registers that any function preserves, so the handler can't use a value
// the caller kept in d0, d1, a0 or a1 across the call.

extern "C" void abort ();

struct guard
{
  long *p;
  guard (long *p) : p (p) { ++*p; }
  ~guard () { --*p; }
};

__attribute__ ((noipa)) __saveallregs void
thrower (int n)
{
  if (n)
    throw n;
}

__attribute__ ((noipa)) long
catcher (long a, long b, long c, long *p, long *q, int n)
{
  a += 1;
  b += 2;
  c += 3;
  ++p;
  ++q;
  try
    {
      guard g (p);
      thrower (n);
      a += 100;
    }
  catch (int e)
    {
      return a + b + c + *p + *q + e;
    }
  return a + b + c + *p + *q;
}

int
main ()
{
  long v[3] = { 0, 1000, 2000 };

  if (catcher (10, 20, 30, v, v + 1, 0) != 3166)
    abort ();
  if (catcher (10, 20, 30, v, v + 1, 7) != 3073)
    abort ();
  return 0;
}
