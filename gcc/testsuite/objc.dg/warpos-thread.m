/* { dg-do link { target powerpc-*-warpos* } } */
/* { dg-do run { target { powerpc-*-warpos* && native } } } */
/* { dg-options "-O2" } */

#include <objc/thr.h>
#include "../../../libgcc/config/rs6000/gthr-warpos.h"

/* Ensure that an Objective-C module initializes the runtime.  */
#ifdef __OBJC__
#include <objc/Object.h>
@interface WarpTask : Object
@end
@implementation WarpTask
@end
#endif

static objc_thread_t root;
static objc_mutex_t mutex;
static objc_condition_t condition;
static int ready, tried, done;

static void *
worker (void *arg)
{
  objc_thread_add ();
  if (!objc_thread_id () || objc_thread_id () == root
      || objc_thread_get_data () || objc_thread_set_data (arg)
      || objc_mutex_trylock (mutex) != -1)
    __builtin_abort ();
  __atomic_store_n (&tried, 1, __ATOMIC_RELEASE);

  if (objc_mutex_lock (mutex) != 1 || objc_thread_get_data () != arg)
    __builtin_abort ();
  ready = 1;
  if (objc_condition_signal (condition))
    __builtin_abort ();
  while (!done)
    if (objc_condition_wait (condition, mutex))
      __builtin_abort ();
  if (objc_mutex_unlock (mutex))
    __builtin_abort ();
  objc_thread_remove ();
  return arg;
}

int
main (void)
{
  __gthread_t thread;
  void *result;
  root = objc_thread_id ();
  mutex = objc_mutex_allocate ();
  condition = objc_condition_allocate ();
  if (!root || !mutex || !condition || objc_thread_set_data (&ready)
      || objc_mutex_lock (mutex) != 1 || objc_mutex_lock (mutex) != 2
      || objc_mutex_unlock (mutex) != 1
      || __gthread_create (&thread, worker, &done))
    __builtin_abort ();

  while (!__atomic_load_n (&tried, __ATOMIC_ACQUIRE))
    objc_thread_yield ();
  while (!ready)
    if (objc_condition_wait (condition, mutex))
      __builtin_abort ();
  done = 1;
  if (objc_condition_broadcast (condition) || objc_mutex_unlock (mutex)
      || __gthread_join (thread, &result) || result != &done
      || objc_thread_get_data () != &ready
      || objc_condition_deallocate (condition)
      || objc_mutex_deallocate (mutex) != 1)
    __builtin_abort ();
  return 0;
}
