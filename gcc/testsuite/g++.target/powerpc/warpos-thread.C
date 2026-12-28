// { dg-do link { target powerpc-*-warpos* } }
// { dg-do run { target { powerpc-*-warpos* && native } } }
// { dg-options "-std=gnu++17 -fexceptions" }

#include <cerrno>
#include <mutex>
#include <thread>

static_assert (alignof (__gthread_mutex_t) >= alignof (void *));
static_assert (alignof (__gthread_recursive_mutex_t) >= alignof (void *));
static_assert (alignof (__gthread_cond_t) >= alignof (void *));
static_assert (sizeof (__gthread_mutex_t) == 60);
static_assert (sizeof (__gthread_recursive_mutex_t) == 60);
static_assert (sizeof (__gthread_cond_t) == 8);

static __gthread_key_t key;
static int calls;

static void
destroy (void *ptr)
{
  if (ptr != &calls || __gthread_getspecific (key))
    __builtin_abort ();
  if (++calls == 1 && __gthread_setspecific (key, ptr))
    __builtin_abort ();
}

int
main ()
{
  const auto root = std::this_thread::get_id ();
  if (root == std::thread::id ())
    __builtin_abort ();

  /* Even an already expired wait must relock the mutex and leave the
     condition with no outstanding waiter.  */
  __gthread_mutex_t mutex;
  __gthread_cond_t cond;
  __gthread_time_t expired = { 0, 0 };
  if (__gthread_mutex_init (&mutex) || __gthread_cond_init (&cond)
      || __gthread_mutex_lock (&mutex)
      || __gthread_cond_timedwait (&cond, &mutex, &expired) != ETIMEDOUT
      || __gthread_mutex_trylock (&mutex) != EBUSY
      || __gthread_mutex_unlock (&mutex) || __gthread_cond_destroy (&cond)
      || __gthread_mutex_destroy (&mutex))
    __builtin_abort ();

  std::once_flag flag;
  try
    {
      std::call_once (flag, [] { throw 7; });
      __builtin_abort ();
    }
  catch (int) {}
  std::call_once (flag, [] { ++calls; });
  std::call_once (flag, [] { __builtin_abort (); });
  if (calls != 1 || __gthread_key_create (&key, destroy))
    __builtin_abort ();

  calls = 0;
  std::thread worker ([root] {
    auto self = std::this_thread::get_id ();
    if (self == root || self == std::thread::id ())
      __builtin_abort ();
    /* A self-join must report deadlock even if main is already waiting
       in worker.join ().  */
    if (__gthread_join (__gthread_self (), nullptr) != EDEADLK)
      __builtin_abort ();
    if (__gthread_setspecific (key, &calls))
      __builtin_abort ();
  });
  worker.join ();
  if (calls != 2 || __gthread_key_delete (key))
    __builtin_abort ();
}
