// The emulated TLS backing store must outlive the C++ destructors,
// including a destructor registered by another destructor.
// { dg-do run }
// { dg-options "-O2 -athread=native" }

#include <cstdlib>
#include <thread>

static int seen;

struct Inner
{
  int value = 0;
  ~Inner () { seen = value; }
};

struct Outer
{
  int value = 0;
  ~Outer ()
  {
    static thread_local Inner late;
    late.value = value;
  }
};

thread_local Outer object;

int
main ()
{
  object.value = 17;
  for (int i = 1; i <= 3; ++i)
    {
      std::thread worker ([i] {
	if (object.value != 0)
	  std::abort ();
	object.value = i;
      });
      worker.join ();
      if (seen != i || object.value != 17)
	std::abort ();
    }
}
