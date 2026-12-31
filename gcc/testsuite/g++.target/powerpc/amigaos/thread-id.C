// The native bootstrap task must have an ID distinct from an empty
// std::thread.  A worker's ID must survive until its parent joins it.
// { dg-do run }
// { dg-options "-std=c++11 -O2 -athread=native" }

#include <cstdlib>
#include <thread>

int
main ()
{
  const auto parent = std::this_thread::get_id ();
  if (parent == std::thread::id ())
    std::abort ();

  for (int i = 0; i != 40; ++i)
    {
      std::thread::id observed;
      std::thread worker ([&] { observed = std::this_thread::get_id (); });
      const auto expected = worker.get_id ();
      worker.join ();
      if (observed != expected || observed == parent
	  || observed == std::thread::id () || worker.joinable ()
	  || std::this_thread::get_id () != parent)
	std::abort ();
    }
}
