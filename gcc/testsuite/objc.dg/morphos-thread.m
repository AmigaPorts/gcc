/* { dg-do link { target powerpc-*-morphos* } } */
/* { dg-do run { target { powerpc-*-morphos* && native } } } */
/* { dg-options "-O2" } */

#include <objc/Object.h>
#include <objc/runtime.h>
#include <objc/thr.h>

static objc_mutex_t mutex;
static objc_condition_t condition;
static objc_thread_t worker;
static int ready;

@interface Worker : Object
+ (id) run: (id) argument;
@end

@implementation Worker
+ (id) run: (id) argument
{
  if (objc_thread_get_data () || objc_thread_set_data (&worker))
    __builtin_abort ();
  objc_thread_yield ();
  if (objc_mutex_lock (mutex) != 1 || objc_thread_id () != worker
      || objc_thread_get_data () != &worker)
    __builtin_abort ();
  ready = 1;
  if (objc_condition_signal (condition) || objc_mutex_unlock (mutex))
    __builtin_abort ();
  if (argument)
    {
      objc_thread_exit ();
      __builtin_abort ();
    }
  return nil;
}
@end

int
main (void)
{
  id object = (id) objc_getClass ("Worker");
  int i;
  mutex = objc_mutex_allocate ();
  condition = objc_condition_allocate ();
  if (!object || !mutex || !condition || objc_thread_set_data (&ready)
      || objc_thread_exit () != -1)
    __builtin_abort ();

  for (i = 0; i < 2; ++i)
    {
      if (objc_mutex_lock (mutex) != 1)
	__builtin_abort ();
      ready = 0;
      worker = objc_thread_detach (@selector (run:), object, i ? object : nil);
      if (!worker || worker == objc_thread_id ())
	__builtin_abort ();
      while (!ready)
	if (objc_condition_wait (condition, mutex))
	  __builtin_abort ();
      if (objc_thread_get_data () != &ready || objc_mutex_unlock (mutex))
	__builtin_abort ();
    }

  if (objc_condition_deallocate (condition)
      || objc_mutex_deallocate (mutex) != 1)
    __builtin_abort ();
  return 0;
}
