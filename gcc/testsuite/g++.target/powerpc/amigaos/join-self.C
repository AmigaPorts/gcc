// The worker must get EDEADLK without losing its parent's right to join.
// { dg-do run }
// { dg-options "-std=c++11 -athread=native" }

#include <condition_variable>
#include <cstdlib>
#include <mutex>
#include <system_error>
#include <thread>

int
main ()
{
  std::mutex mutex;
  std::condition_variable done;
  bool checked = false;
  std::unique_lock<std::mutex> lock (mutex);
  std::thread worker ([&] {
    // Wait until the parent has finished constructing worker.
    std::lock_guard<std::mutex> guard (mutex);
    try
      {
	worker.join ();
	std::abort ();
      }
    catch (const std::system_error& e)
      {
	if (e.code () != std::errc::resource_deadlock_would_occur)
	  std::abort ();
      }
    checked = true;
    done.notify_one ();
  });
  done.wait (lock, [&] { return checked; });
  lock.unlock ();
  worker.join ();
}
