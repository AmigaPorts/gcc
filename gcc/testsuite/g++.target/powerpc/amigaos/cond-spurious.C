// A task woken by SIGF_SINGLE can return from wait without notify_one.
// It must no longer be on the condition's wait list at that point.
// { dg-do run }
// { dg-options "-O2 -athread=native" }

#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <mutex>
#include <thread>
#include <proto/exec.h>

int
main ()
{
  std::mutex mutex;
  std::condition_variable cv;
  auto *task = IExec->FindTask (nullptr);

  for (int timed = 0; timed < 2; ++timed)
    {
      std::unique_lock<std::mutex> lock (mutex);
      std::thread sender ([&] {
	// Acquiring this lock ensures the main task has queued its wait.
	std::lock_guard<std::mutex> guard (mutex);
	IExec->Signal (task, SIGF_SINGLE);
      });
      if (timed)
	cv.wait_for (lock, std::chrono::seconds (2));
      else
	cv.wait (lock);
      lock.unlock ();
      sender.join ();

      // With no waiters left, notify_one must not signal the main task.
      IExec->SetSignal (0, SIGF_SINGLE);
      cv.notify_one ();
      if (IExec->SetSignal (0, SIGF_SINGLE) & SIGF_SINGLE)
	std::abort ();
    }
}
