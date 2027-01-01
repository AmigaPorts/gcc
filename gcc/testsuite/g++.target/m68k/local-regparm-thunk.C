// { dg-do run }
// { dg-options "-O3 -fno-inline-small-functions -fno-inline-functions -fno-inline-functions-called-once" }

// IPA-CP clones C::get for K = 7, and the thunk that adjusts "this" with it.
// The thunk expects "this" on the stack, so the clone must do so, too.

int r, z = 5;

struct A { int a; virtual int other (int) { return 1; } };
struct B { int b; virtual int get (int k, int *q) = 0; };

namespace {
struct C : A, B
{
  int c;
  __attribute__ ((noinline)) int get (int k, int *q) override
  {
    for (int i = 0; i < 100; i++)
      {
	if (k == 7)
	  r += i;
	else
	  r += q[i % 3] / k * c;
	if (k > 9)
	  r ^= k;
      }
    return c + k + *q;
  }
};
}

__attribute__ ((noipa)) int
get7 (B *b)
{
  int s = 0;
  for (int i = 0; i < 10; i++)
    s += b->get (7, &z);
  return s;
}

__attribute__ ((noipa)) int
getk (B *b, int k, int *q)
{
  return b->get (k, q);
}

int
main ()
{
  C c;
  int q[3] = {1, 2, 3};
  c.c = 1000;
  if (get7 (&c) != 10120 || getk (&c, 11, q) != 1012)
    __builtin_abort ();
  return 0;
}
