// Deletion must release every task's association without calling the
// destructor.  A recycled native key must start empty.
// { dg-do run }
// { dg-options "-std=c++11 -O2 -athread=native" }

#include <bits/gthr.h>
#include <cstdlib>
#include <thread>

static void
unexpected (void *)
{
  std::abort ();
}

int
main ()
{
  __gthread_key_t keep, key;
  if (__gthread_key_create (&keep, nullptr)
      || __gthread_setspecific (keep, &keep)
      || __gthread_key_create (&key, unexpected)
      || __gthread_setspecific (key, &key))
    std::abort ();

  std::thread worker ([&] {
    __gthread_key_t next;
    if (__gthread_getspecific (key)
	|| __gthread_setspecific (key, &key)
	|| __gthread_key_delete (key)
	|| __gthread_key_create (&next, nullptr)
	|| next.id != key.id
	|| __gthread_getspecific (next))
      std::abort ();
    key = next;
  });
  worker.join ();

  if (__gthread_getspecific (key)
      || __gthread_getspecific (keep) != &keep
      || __gthread_key_delete (key)
      || __gthread_key_delete (keep))
    std::abort ();
}
