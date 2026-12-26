/* Threads compatibility routines for libgcc2 and libobjc.  */
/* Compile this one with gcc.  */
/* Copyright (C) 1997-2018 Free Software Foundation, Inc.

This file is part of GCC.

GCC is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free
Software Foundation; either version 3, or (at your option) any later
version.

GCC is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

Under Section 7 of GPL version 3, you are granted additional
permissions described in the GCC Runtime Library Exception, version
3.1, as published by the Free Software Foundation.

You should have received a copy of the GNU General Public License and
a copy of the GCC Runtime Library Exception along with this program;
see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
<http://www.gnu.org/licenses/>.  */

#ifndef GCC_GTHR_WARPOS_H
#define GCC_GTHR_WARPOS_H

#include <stdlib.h>

typedef struct { int data1, data2; } __gthread_once_t;

typedef struct { long unsigned int id; } __gthread_key_t;

/* Preserve the SDK storage sizes and align embedded semaphores and pointers
   even when the preceding member is a byte.  */
typedef struct
{
  char data[60] __attribute__ ((__aligned__ (4)));
} __gthread_mutex_t;

typedef struct
{
  char data[60] __attribute__ ((__aligned__ (4)));
} __gthread_recursive_mutex_t;

typedef struct
{
  char data[8] __attribute__ ((__aligned__ (4)));
} __gthread_cond_t;

typedef int __gthread_t;
typedef struct { int seconds; long nanoseconds;} __gthread_time_t;
#define __GTHREAD_TIME_INIT { 0, 0 }

#define __GTHREADS 1
#define __GTHREADS_CXX0X 1
#define __GTHREAD_HAS_COND 1

#define __GTHREAD_ONCE_INIT {0,0}
//#define __GTHREAD_MUTEX_INIT 0
#define __GTHREAD_MUTEX_INIT_FUNCTION(mx) __gthread_mutex_init(mx)
//#define __GTHREAD_RECURSIVE_MUTEX_INIT 0
#define __GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION(mx) __gthread_recursive_mutex_init(mx)

//#define __GTHREAD_COND_INIT 0
#define __GTHREAD_COND_INIT_FUNCTION(cond) __gthread_cond_init(cond)

#ifdef __cplusplus
extern "C"
{
#endif

int
__gthread_active_p (void);

int
__gthread_once (__gthread_once_t *__once, void (*__func) (void));

int
__gthread_key_create (__gthread_key_t *__key, void (*destroy) (void *));

int
__gthread_key_delete (__gthread_key_t __key);

void *
__gthread_getspecific (__gthread_key_t __key);

int
__gthread_setspecific (__gthread_key_t __key, const void *__v);

int
__gthread_mutex_init (__gthread_mutex_t *__mutex);

int
__gthread_mutex_destroy (__gthread_mutex_t *__mutex);

int
__gthread_mutex_lock (__gthread_mutex_t *__mutex);

int
__gthread_mutex_trylock (__gthread_mutex_t *__mutex);

int
__gthread_mutex_unlock (__gthread_mutex_t *__mutex);

int
__gthread_recursive_mutex_init (__gthread_recursive_mutex_t *__mutex);

int
__gthread_recursive_mutex_lock (__gthread_recursive_mutex_t *__mutex);

int
__gthread_recursive_mutex_trylock (__gthread_recursive_mutex_t *__mutex);

int
__gthread_recursive_mutex_unlock (__gthread_recursive_mutex_t *__mutex);

int
__gthread_recursive_mutex_destroy (__gthread_recursive_mutex_t *__mutex);

/******************************************************************************/

int
__gthread_cond_init (__gthread_cond_t *cond);

int
__gthread_cond_signal (__gthread_cond_t *__cond);

int
__gthread_cond_broadcast (__gthread_cond_t *cond);

int
__gthread_cond_wait (__gthread_cond_t *cond, __gthread_mutex_t *mutex);

int
__gthread_cond_wait_recursive (__gthread_cond_t *cond,
			       __gthread_recursive_mutex_t *mutex);

int
__gthread_cond_timedwait (__gthread_cond_t *cond,
			    __gthread_mutex_t *mutex,
			    const __gthread_time_t *abs_timeout);

int
__gthread_cond_destroy (__gthread_cond_t *__cond);

/******************************************************************************/

int
__gthread_create (__gthread_t *thread, void *(*func) (void*), void *args);

int
__gthread_join (__gthread_t thread, void **value_ptr);

int
__gthread_detach (__gthread_t thread);

int
__gthread_equal (__gthread_t t1, __gthread_t t2);

__gthread_t
__gthread_self (void);

int
__gthread_yield (void);

int
__gthread_mutex_timedlock (__gthread_mutex_t *m, const __gthread_time_t *abs_timeout);

int
__gthread_recursive_mutex_timedlock (__gthread_recursive_mutex_t *m,
				    const __gthread_time_t *abs_time);

/* Externally managed WarpOS tasks can enter and leave libobjc without
   having been created by __gthread_create.  */
int __gthread_objc_thread_add (void);
void __gthread_objc_thread_remove (void);
int __gthread_objc_thread_set_data (void *);
void *__gthread_objc_thread_get_data (void);

#ifdef _LIBOBJC

#define __GTHREAD_OBJC_REGISTER_THREADS 1
#define __GTHREAD_OBJC_NO_EXIT 1

static inline int
__gthread_objc_init_thread_system (void)
{
  if (__gthread_self () <= 0)
    _objc_abort ("Cannot initialize the WarpOS thread store.\n");
  return 0;
}

static inline int
__gthread_objc_close_thread_system (void)
{
  return 0;
}

/* libobjc's detach trampoline requires a non-returning thread exit.
   WarpOS tasks must return through their owner's cleanup path instead.
   Support callers that manage task lifetime with objc_thread_add/remove.  */
static inline objc_thread_t
__gthread_objc_thread_detach (void (*func) (void *) __attribute__ ((__unused__)),
			      void *arg __attribute__ ((__unused__)))
{
  return NULL;
}

static inline int
__gthread_objc_thread_set_priority (int priority __attribute__ ((__unused__)))
{
  return -1;
}

static inline int
__gthread_objc_thread_get_priority (void)
{
  return OBJC_THREAD_INTERACTIVE_PRIORITY;
}

static inline void
__gthread_objc_thread_yield (void)
{
  __gthread_yield ();
}

static inline objc_thread_t
__gthread_objc_thread_id (void)
{
  __gthread_t thread = __gthread_self ();
  if (thread <= 0)
    _objc_abort ("Unregistered WarpOS task called libobjc.\n");
  return (objc_thread_t) (long) thread;
}

static inline int
__gthread_objc_mutex_allocate (objc_mutex_t mutex)
{
  mutex->backend = objc_malloc (sizeof (__gthread_mutex_t));
  if (__gthread_mutex_init (mutex->backend))
    {
      objc_free (mutex->backend);
      return -1;
    }
  return 0;
}

static inline int
__gthread_objc_mutex_deallocate (objc_mutex_t mutex)
{
  /* objc_mutex_deallocate locks the mutex before calling us.  */
  if (__gthread_mutex_unlock (mutex->backend)
      || __gthread_mutex_destroy (mutex->backend))
    return -1;
  objc_free (mutex->backend);
  return 0;
}

static inline int
__gthread_objc_mutex_lock (objc_mutex_t mutex)
{
  return __gthread_mutex_lock (mutex->backend) ? -1 : 0;
}

static inline int
__gthread_objc_mutex_trylock (objc_mutex_t mutex)
{
  return __gthread_mutex_trylock (mutex->backend) ? -1 : 0;
}

static inline int
__gthread_objc_mutex_unlock (objc_mutex_t mutex)
{
  return __gthread_mutex_unlock (mutex->backend) ? -1 : 0;
}

static inline int
__gthread_objc_condition_allocate (objc_condition_t condition)
{
  condition->backend = objc_malloc (sizeof (__gthread_cond_t));
  if (__gthread_cond_init (condition->backend))
    {
      objc_free (condition->backend);
      return -1;
    }
  return 0;
}

static inline int
__gthread_objc_condition_deallocate (objc_condition_t condition)
{
  if (__gthread_cond_destroy (condition->backend))
    return -1;
  objc_free (condition->backend);
  return 0;
}

static inline int
__gthread_objc_condition_wait (objc_condition_t condition, objc_mutex_t mutex)
{
  return __gthread_cond_wait (condition->backend, mutex->backend) ? -1 : 0;
}

static inline int
__gthread_objc_condition_broadcast (objc_condition_t condition)
{
  return __gthread_cond_broadcast (condition->backend) ? -1 : 0;
}

static inline int
__gthread_objc_condition_signal (objc_condition_t condition)
{
  return __gthread_cond_signal (condition->backend) ? -1 : 0;
}

#endif /* _LIBOBJC */

#ifdef __cplusplus
}
#endif

#endif /* ! GCC_GTHR_WARPOS_H */
