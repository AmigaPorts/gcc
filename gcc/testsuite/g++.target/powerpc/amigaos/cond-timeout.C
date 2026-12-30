// The native runtime must distinguish a timer expiry from a notification.
// { dg-do run }
// { dg-options "-O2 -athread=native" }

#include <bits/gthr.h>
#include <cerrno>
#include <cstdlib>

int
main ()
{
  __gthread_mutex_t mutex;
  __gthread_cond_t cond;
  const __gthread_time_t past = { 1, 0 };
  if (__gthread_mutex_init (&mutex) || __gthread_cond_init (&cond)
      || __gthread_mutex_lock (&mutex))
    std::abort ();

  // An unrelated signal can cause a spurious wake.
  for (int i = 0; i != 4; ++i)
    {
      int err = __gthread_cond_timedwait (&cond, &mutex, &past);
      if (err == ETIMEDOUT)
	{
	  if (__gthread_mutex_unlock (&mutex) || __gthread_cond_destroy (&cond)
	      || __gthread_mutex_destroy (&mutex))
	    std::abort ();
	  return 0;
	}
      if (err)
	std::abort ();
    }
  std::abort ();
}
