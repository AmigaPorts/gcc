/**
 * This is the native implementation of gcc threads abstraction. The advantage
 * over the pthreads one is that no pthreads.library is needed.
 *
 * (c) 2018 by Sebastian Bauer
 *
 * Dennis van der Boon (Hedeon, https://github.com/DvdBoon) adapted the
 * MorphOS gthread implementation for WarpOS.
 * https://github.com/DvdBoon/ppc-warpos-gcc
 */

#include "gthr-warpos.h"

#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <string.h>
#include <sys/time.h>

#pragma pack(push,2)
#include <dos/dos.h>
#include <powerpc/powerpc_protos.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#define UNUSED __attribute__((unused))

/******************************************************************************/

#pragma GCC diagnostic ignored "-Wdeprecated-declarations"

/******************************************************************************/

#ifdef __cplusplus
extern "C"
{
#endif

/******************************************************************************/

typedef struct
{
  union
  {
    __gthread_mutex_t gmutex;
    struct
    {
      struct SignalSemaphorePPC sem;
      uint8_t recursive;
      uint8_t state;
      unsigned int acquired;
    } i;
  } u;
} __internal_gthread_mutex_t;

typedef struct
{
  union
  {
    __gthread_cond_t gcond;
    struct
    {
      struct threadentry *first_in_cond_wait_list;
    } i;
  } u;
} __internal_gthread_cond_t;

/******************************************************************************/

/* The once flag uses an atomic int.  The SDK exports opaque storage for
   mutexes and conditions, so check both its size and its alignment.  */
_Static_assert (__atomic_always_lock_free (sizeof (int), 0),
		"WarpOS once needs atomic int");
_Static_assert (sizeof (__gthread_mutex_t) >= sizeof (__internal_gthread_mutex_t)
		&& _Alignof (__gthread_mutex_t)
		   >= _Alignof (__internal_gthread_mutex_t),
		"WarpOS mutex storage");
_Static_assert (sizeof (__gthread_recursive_mutex_t)
		>= sizeof (__internal_gthread_mutex_t)
		&& _Alignof (__gthread_recursive_mutex_t)
		   >= _Alignof (__internal_gthread_mutex_t),
		"WarpOS recursive mutex storage");
_Static_assert (sizeof (__gthread_cond_t) >= sizeof (__internal_gthread_cond_t)
		&& _Alignof (__gthread_cond_t)
		   >= _Alignof (__internal_gthread_cond_t),
		"WarpOS condition storage");

/******************************************************************************/

/* We keep the entries of each key organized as a single linked list */
struct threadentry
{
  struct threadentry *next;

  struct TaskPPC *process;
  int id;

  /* libobjc can register a task whose lifetime belongs to the caller.  */
  int external;
  void *objc_data;

  /* Only one joiner may claim the entry.  */
  int joining;

  /* The call to entry() has already been returned */
  int finished;

  /* Valid if finished is set */
  void *result;

  /* Thread is detached (and cannot be joined) */
  int detached;

  void *(*entry) (void*);
  void *args;

  /* A thread can only wait on one condition.  wait_link points to the
     link that contains this entry, or is NULL once it was notified.  */
  struct threadentry *next_in_cond_wait_list;
  struct threadentry **wait_link;

  /* Mask of the signal that ends this thread's condition waits.  */
  ULONG cond_signal;
};

typedef struct threadentry threadentry_t;

typedef struct
{
  struct SignalSemaphorePPC sem;

  /* Singlely-linked list of threads */
  threadentry_t *threads;

  unsigned int next_thread_id;
} threadstore_t;

/******************************************************************************/

int
__gthread_active_p (void)
{
  /* Thread-system is always active as we have to be explicitly linked to the
   * final binary.
   */
  return 1;
}

/******************************************************************************/

/* The SDK's std::call_once does not catch exceptions from the callback.
   A cleanup in this frame lets a waiter retry even with those headers.  */
static void
reset_once (__gthread_once_t **guard)
{
  if (*guard)
    __atomic_store_n (&(*guard)->data1, 0, __ATOMIC_RELEASE);
}

int
__gthread_once (__gthread_once_t *once, void (*func) (void))
{
  if (!once || !func)
    return EINVAL;

  /* Preserve the SDK's two-word layout.  Only the first word is needed:
     zero means idle, -1 means running, and 1 means complete.  */
  for (;;)
    {
      int state = __atomic_load_n (&once->data1, __ATOMIC_ACQUIRE);
      if (state == 1)
	return 0;
      if (state == 0
	  && __atomic_compare_exchange_n (&once->data1, &state, -1, 0,
					  __ATOMIC_ACQUIRE, __ATOMIC_RELAXED))
	{
	  __gthread_once_t *guard __attribute__ ((cleanup (reset_once))) = once;
	  func ();
	  guard = NULL;
	  __atomic_store_n (&once->data1, 1, __ATOMIC_RELEASE);
	  return 0;
	}
      __gthread_yield ();
    }
}

/******************************************************************************/

/* Memory that can outlive the thread that asks for it.

   AllocVecPPC takes memory from the pools of the calling task, and WarpOS
   frees those when the task ends.  So whatever a thread can leave behind
   for others comes from a pool of the task that was there before the first
   thread.  Any task can use a pool, WarpOS does the locking.  */
static APTR shared_pool;
static struct TaskPPC *shared_owner;
static __gthread_once_t shared_once = __GTHREAD_ONCE_INIT;

static void
init_shared (void)
{
  /* For a program that was started from a shell this task can live until the
     shell is closed.  A puddle stays as long as one block in it is used, and
     WarpOS 16.1 keeps even an empty one until the task ends.  So keep them
     small.  */
  shared_owner = FindTaskPPC (NULL);
  shared_pool = CreatePoolPPC (MEMF_PUBLIC, 0x1000, 0x800);
}

static void *
alloc_shared (ULONG size)
{
  void *mem = AllocPooledPPC (shared_pool, size);
  if (mem)
    memset (mem, 0, size);
  return mem;
}

static void
free_shared (void *mem, ULONG size)
{
  FreePooledPPC (shared_pool, mem, size);
}

/******************************************************************************/

/* What to free with the semaphore of a mutex.  */
enum
{
  SEM_NONE,	/* Not initialized.  */
  SEM_WARPOS,	/* The block of InitSemaphorePPC.  */
  SEM_SHARED	/* Our own block.  */
};

/* A semaphore needs a block of 32 bytes that is aligned to 32.  The word
   before it points to the start of the allocation.  */
#define SEM_BLOCK 32
#define SEM_BLOCK_ALLOC (SEM_BLOCK + SEM_BLOCK - 1 + sizeof (APTR))

/* InitSemaphorePPC of WarpOS 16.1 takes the block with AllocVecPPC, so it is
   gone when the calling thread ends.  A mutex can be used longer than that.
   So for a thread do the work of InitSemaphorePPC here, with a shared block.
   Return what to free, or SEM_NONE if there is no memory.  */
static int
init_semaphore (struct SignalSemaphorePPC *sem)
{
  /* WarpOS requires zeroed input.  */
  memset (sem, 0, sizeof (*sem));

  if (!shared_pool || FindTaskPPC (NULL) == shared_owner)
    return InitSemaphorePPC (sem) == SSPPC_SUCCESS ? SEM_WARPOS : SEM_NONE;

  char *mem = (char *) alloc_shared (SEM_BLOCK_ALLOC);
  if (!mem)
    return SEM_NONE;
  char *block = (char *) (((ULONG) mem + sizeof (APTR) + SEM_BLOCK - 1)
			  & -SEM_BLOCK);
  ((APTR *) block)[-1] = mem;

  struct MinList *queue = &sem->ssppc_SS.ss_WaitQueue;
  queue->mlh_Head = (struct MinNode *) &queue->mlh_Tail;
  queue->mlh_TailPred = (struct MinNode *) &queue->mlh_Head;
  sem->ssppc_SS.ss_QueueCount = -1;
  sem->ssppc_reserved = block;
  return SEM_SHARED;
}

static void
free_semaphore (struct SignalSemaphorePPC *sem, int state)
{
  if (state == SEM_SHARED)
    {
      free_shared (((APTR *) sem->ssppc_reserved)[-1], SEM_BLOCK_ALLOC);
      sem->ssppc_reserved = NULL;
    }
  else if (state == SEM_WARPOS)
    FreeSemaphorePPC (sem);
}

/******************************************************************************/

/* We keep the entries of each key organized as a single linked list */
struct keyentry
{
  struct keyentry *next;
  struct TaskPPC *task;
  const void *data;
};

typedef struct keyentry keyentry_t;

struct key
{
  keyentry_t *first;
  void (*destroy) (void *);
};

/* The number of keys that need no array of their own.  */
#define FIRST_KEYS 12

typedef struct
{
  struct SignalSemaphorePPC sem;

  /* Each key is a single slot */
  struct key *keys;
  struct key first_keys[FIRST_KEYS];

  /* How many new keys */
  int num_key_entries;

  /* How many keys are allocated in total */
  int num_key_entries_allocated;

  int num_threads;
} keystore_t;

static keystore_t *keystore;
static __gthread_once_t keystore_once = __GTHREAD_ONCE_INIT;

/**
 * Initialize our keystore.
 */
static void init_keystore(void)
{
  __gthread_once (&shared_once, init_shared);
  if (!shared_pool)
    return;
  if (!(keystore = (keystore_t *)AllocVecPPC (sizeof(*keystore), MEMF_CLEAR, 0L)))
    return;
  if (InitSemaphorePPC (&keystore->sem) == SSPPC_SUCCESS)
    {
      keystore->keys = keystore->first_keys;
      keystore->num_key_entries_allocated = FIRST_KEYS;
      return;
    }
  FreeVecPPC (keystore);
  keystore = NULL;
}

int __gthread_key_create (__gthread_key_t *__key, void (*destroy) (void *))
{
  /* Initialize our private keystore, but only once */
  __gthread_once (&keystore_once, init_keystore);

  if (!keystore)
    return ENOMEM;

  ObtainSemaphorePPC (&keystore->sem);
  if (keystore->num_key_entries >= keystore->num_key_entries_allocated)
    {
      struct key *new_keys;
      int new_num_key_entries_allocated = keystore->num_key_entries_allocated * 2 + 4;

      /* The thread that creates a key can end before the others do.  */
      if (!(new_keys = (struct key *)alloc_shared (sizeof(*new_keys) * new_num_key_entries_allocated)))
	{
	  ReleaseSemaphorePPC (&keystore->sem);
	  return ENOMEM;
	}
      memcpy (new_keys, keystore->keys, keystore->num_key_entries * sizeof(*new_keys));
      if (keystore->keys != keystore->first_keys)
	free_shared (keystore->keys, keystore->num_key_entries_allocated * sizeof(*new_keys));
      keystore->keys = new_keys;
      keystore->num_key_entries_allocated = new_num_key_entries_allocated;
    }
  keystore->keys[keystore->num_key_entries].first = NULL;
  keystore->keys[keystore->num_key_entries].destroy = destroy;

  __key->id = keystore->num_key_entries++;

  ReleaseSemaphorePPC (&keystore->sem);
  return 0;
}

int
__gthread_key_delete (__gthread_key_t __key)
{
  ObtainSemaphorePPC (&keystore->sem);

  struct key *key = &keystore->keys[__key.id];
  while (key->first)
    {
      keyentry_t *entry = key->first;
      key->first = entry->next;
      free_shared (entry, sizeof (*entry));
    }
  key->destroy = NULL;

  ReleaseSemaphorePPC (&keystore->sem);
  return 0;
}

/**
 * Find the key entry that corresponds to id and task.
 *
 * @return the key entry or NULL.
 */
static keyentry_t *find_keyentry (int id, struct TaskPPC *task)
{
  keyentry_t *entry;
  entry = keystore->keys[id].first;
  while (entry)
    {
      if (entry->task == task)
	  break;
      entry = entry->next;
    }
  return entry;
}

void *
__gthread_getspecific (__gthread_key_t __key)
{
  struct TaskPPC *this_task;
  keyentry_t *entry;

  this_task = FindTaskPPC(NULL);

  ObtainSemaphoreSharedPPC (&keystore->sem);
  entry = find_keyentry (__key.id, this_task);
  const void *value = entry ? entry->data : NULL;
  ReleaseSemaphorePPC (&keystore->sem);
  return (void *) value;
}

int
__gthread_setspecific (__gthread_key_t __key, const void *__v)
{
  struct TaskPPC *this_task;
  keyentry_t *entry;

  this_task = FindTaskPPC(NULL);

  ObtainSemaphorePPC (&keystore->sem);
  if (!(entry = find_keyentry(__key.id, this_task)))
    {
      /* Specific not found for this task, allocate a new entry */
      if (!(entry = (keyentry_t *)alloc_shared (sizeof (keyentry_t))))
	{
	  ReleaseSemaphorePPC (&keystore->sem);
	  return ENOMEM;
	}
      entry->task = this_task;
      /* entry->data will be set in the following */
      entry->next = keystore->keys[__key.id].first;
      keystore->keys[__key.id].first = entry;
    }
  entry->data = __v;
  ReleaseSemaphorePPC (&keystore->sem);
  return 0;
}

/******************************************************************************/

/* Make sure that a mutex has its semaphore before it is locked.

   libstdc++ has static mutexes with a destructor, such as the one of the
   global locale.  Static objects that are destructed later can still use
   them, so locking a destroyed mutex has to work: make its semaphore again.
   This also gives a second chance to a mutex that got no memory when it was
   made.  Return zero if there is no memory.  */
static int
mutex_ready (__internal_gthread_mutex_t *mx)
{
  static int busy;

  if (__atomic_load_n (&mx->u.i.state, __ATOMIC_ACQUIRE) != SEM_NONE)
    return 1;

  while (__atomic_exchange_n (&busy, 1, __ATOMIC_ACQUIRE))
    __gthread_yield ();
  int state = mx->u.i.state;
  if (state == SEM_NONE)
    {
      state = init_semaphore (&mx->u.i.sem);
      __atomic_store_n (&mx->u.i.state, state, __ATOMIC_RELEASE);
    }
  __atomic_store_n (&busy, 0, __ATOMIC_RELEASE);
  return state != SEM_NONE;
}

int
__gthread_mutex_destroy (__gthread_mutex_t *__mutex)
{
  __internal_gthread_mutex_t *mx = (__internal_gthread_mutex_t *) __mutex;

  if (mx->u.i.state == SEM_NONE)
    return EINVAL;
  if (mx->u.i.acquired)
    return EBUSY;
  free_semaphore (&mx->u.i.sem, mx->u.i.state);
  mx->u.i.state = SEM_NONE;
  return 0;
}

int
__gthread_mutex_init (__gthread_mutex_t *__mutex)
{
  __internal_gthread_mutex_t *mx = (__internal_gthread_mutex_t *)__mutex;

  /* The SDK's noexcept std::mutex constructor ignores the return code, so
     keep failed objects away from the semaphore APIs, including free.  */
  mx->u.i.recursive = 0;
  mx->u.i.acquired = 0;
  mx->u.i.state = init_semaphore (&mx->u.i.sem);
  return mx->u.i.state == SEM_NONE ? ENOMEM : 0;
}

int
__gthread_mutex_lock (__gthread_mutex_t *__mutex)
{
  __internal_gthread_mutex_t *mx = (__internal_gthread_mutex_t *)__mutex;

  if (!mutex_ready (mx))
    return ENOMEM;
  ObtainSemaphorePPC (&mx->u.i.sem);
  if (!mx->u.i.recursive && mx->u.i.acquired)
    {
      /* Deadlock */
      ReleaseSemaphorePPC (&mx->u.i.sem);
      return EBUSY;
    }
  mx->u.i.acquired++;
  return 0;
}

int
__gthread_mutex_trylock (__gthread_mutex_t *__mutex)
{
  __internal_gthread_mutex_t *mx = (__internal_gthread_mutex_t *)__mutex;

  if (!mutex_ready (mx))
    return ENOMEM;
  if (AttemptSemaphorePPC (&mx->u.i.sem))
    {
      if (!mx->u.i.recursive && mx->u.i.acquired)
	{
	  ReleaseSemaphorePPC (&mx->u.i.sem);
	  return EBUSY;
	}
      mx->u.i.acquired++;
      return 0;
    }
  return EBUSY;
}

int
__gthread_mutex_unlock (__gthread_mutex_t *__mutex)
{
  __internal_gthread_mutex_t *mx = (__internal_gthread_mutex_t *)__mutex;

  if (mx->u.i.state == SEM_NONE)
    return ENOMEM;
  mx->u.i.acquired--;
  ReleaseSemaphorePPC (&mx->u.i.sem);
  return 0;
}

/******************************************************************************/

int
__gthread_recursive_mutex_init (__gthread_recursive_mutex_t *__mutex)
{
  int err;
  if (!(err = __gthread_mutex_init ((__gthread_mutex_t*)__mutex)))
    {
      __internal_gthread_mutex_t *mx = (__internal_gthread_mutex_t *)__mutex;
      mx->u.i.recursive = 1;
    }
  return err;
}

int
__gthread_recursive_mutex_lock (__gthread_recursive_mutex_t *__mutex)
{
  return __gthread_mutex_lock ((__gthread_mutex_t*)__mutex);
}

int
__gthread_recursive_mutex_trylock (__gthread_recursive_mutex_t *__mutex)
{
  return __gthread_mutex_trylock ((__gthread_mutex_t*)__mutex);
}

int
__gthread_recursive_mutex_unlock (__gthread_recursive_mutex_t *__mutex)
{
  return __gthread_mutex_unlock ((__gthread_mutex_t*)__mutex);
}

int
__gthread_recursive_mutex_destroy (__gthread_recursive_mutex_t *__mutex)
{
  return __gthread_mutex_destroy ((__gthread_mutex_t*)__mutex);
}

/******************************************************************************/

/* Number of microseconds to sleep between retries in the timed locks.  */
#define __GTHREAD_TIMEDLOCK_SLICE 1000

/* libstdc++ hands these functions an ABSOLUTE deadline, not an interval:
   <mutex> builds __gthread_time_t from __s.time_since_epoch() after
   steady_clock::now() + rel, and in this build steady_clock::now() is
   system_clock::now() (chrono.cc:93, _GLIBCXX_USE_CLOCK_MONOTONIC undefined),
   which uses gettimeofday.  So convert the deadline to a wait in
   microseconds here.  Done without 64-bit arithmetic to keep this file from
   depending on other libgcc members.  */
static ULONG
__gthread_wait_usec (const __gthread_time_t *abs_time)
{
  struct timeval now;
  long ds, du;

  if (abs_time == NULL)
    return 0;
  if (gettimeofday (&now, NULL) != 0)
    return 0;

  ds = (long) abs_time->seconds - (long) now.tv_sec;
  du = (abs_time->nanoseconds / 1000) - (long) now.tv_usec;

  if (du < 0)
    {
      du += 1000000;
      ds -= 1;
    }

  if (ds < 0)
    return 0;                   /* already expired */
  if (ds > 4000)
    return (ULONG) 0xFFFFFFFF;  /* clamp: ULONG microseconds would overflow */

  return (ULONG) ds * 1000000UL + (ULONG) du;
}

/* WarpOS has no timed semaphore obtain, so retry AttemptSemaphorePPC() and
 * sleep between tries until the budget is used up.
 *
 * The time argument is an absolute deadline; __gthread_wait_usec() above
 * turns it into the microseconds left to wait.
 */
int
__gthread_mutex_timedlock (__gthread_mutex_t *__mutex,
			   const __gthread_time_t *abs_timeout)
{
  __internal_gthread_mutex_t *mx = (__internal_gthread_mutex_t *)__mutex;

  if (__mutex == NULL || abs_timeout == NULL)
    return EINVAL;
  if (!mutex_ready (mx))
    return ENOMEM;

  for (;;)
    {
      ULONG remaining, slice;

      if (AttemptSemaphorePPC (&mx->u.i.sem))
	{
	  if (!mx->u.i.recursive && mx->u.i.acquired)
	    {
	      /* Held already and not recursive: give it straight back.  */
	      ReleaseSemaphorePPC (&mx->u.i.sem);
	      return EBUSY;
	    }
	  mx->u.i.acquired++;
	  return 0;
	}

      /* Ask the clock again every pass instead of decrementing a budget.
       * WaitTime() can sleep longer than asked - it rounds up to a tick -
       * and subtracting the *intended* slice would accumulate that error
       * over the thousands of passes a multi-second wait takes.  Measured
       * before this change: a 3 s deadline came back after 4 s.  Reading
       * the deadline afresh bounds the overshoot at one slice however long
       * WaitTime() really sleeps.
       */
      remaining = __gthread_wait_usec (abs_timeout);
      if (remaining == 0)
	return ETIMEDOUT;

      slice = remaining < __GTHREAD_TIMEDLOCK_SLICE
		? remaining : __GTHREAD_TIMEDLOCK_SLICE;
      WaitTime (0L, slice);
    }
}

int
__gthread_recursive_mutex_timedlock (__gthread_recursive_mutex_t *__mutex,
				     const __gthread_time_t *abs_time)
{
  return __gthread_mutex_timedlock ((__gthread_mutex_t *) __mutex, abs_time);
}

/******************************************************************************/

static threadstore_t *threadstore;
static __gthread_once_t threadstore_once = __GTHREAD_ONCE_INIT;

/**
 * Allocate data structure for a new thread and prepare it with
 * a new id.  The thread that creates another one can end first, so the
 * memory must not belong to it.
 */
static threadentry_t *__gthread_new_threadentry (void)
{
  threadentry_t *thr;
  int thr_id;

  if (!(thr = (threadentry_t *)alloc_shared (sizeof (*thr))))
    return NULL;

  ObtainSemaphorePPC (&threadstore->sem);
  if (threadstore->next_thread_id > INT_MAX)
    {
      ReleaseSemaphorePPC (&threadstore->sem);
      free_shared (thr, sizeof (*thr));
      return NULL;
    }
  thr_id = threadstore->next_thread_id++;
  ReleaseSemaphorePPC (&threadstore->sem);

  thr->id = thr_id;

  return thr;
}

/* A condition wait cannot use SIGF_SINGLE.  While a thread is queued on
   a condition it also obtains semaphores, in WaitTime and to lock the
   mutex again, and a contended ObtainSemaphorePPC clears SIGF_SINGLE and
   waits for it itself.  So each thread is woken with a signal of its own,
   which only its task can allocate.  A thread whose task has none left
   polls: see poll_cond_wait.  */
static void
alloc_cond_signal (threadentry_t *thr)
{
  LONG bit = AllocSignalPPC (-1);
  if (bit >= 0)
    thr->cond_signal = 1UL << bit;
}

/**
 * Initialize our threadstore.
 */
static void init_threadstore (void)
{
  threadentry_t *thr;

  __gthread_once (&shared_once, init_shared);
  if (!shared_pool)
    return;
  if (!(threadstore = (threadstore_t *)AllocVecPPC (sizeof(*threadstore), MEMF_CLEAR, 0L)))
    return;
  if (InitSemaphorePPC (&threadstore->sem) != SSPPC_SUCCESS)
    goto bailout;
  /* A default-constructed std::thread::id has native handle zero.  */
  threadstore->next_thread_id = 1;

  /* Create thread structure for this thread (aka root thread).  It stays
     until the program ends, so it must not keep a puddle of the shared
     pool.  */
  if (!(thr = (threadentry_t *)AllocVecPPC (sizeof (*thr), MEMF_CLEAR, 0L)))
    {
      FreeSemaphorePPC (&threadstore->sem);
      goto bailout;
    }
  alloc_cond_signal (thr);
  thr->id = threadstore->next_thread_id++;
  thr->process = FindTaskPPC(NULL);

  threadstore->threads = thr;
  return;
bailout:
  FreeVecPPC (threadstore);
  threadstore = NULL;
}

/* Unlink before invoking a destructor.  It may set the key again, delete
   a key or move the key array by allocating additional keys.  Bound the
   retries as for POSIX thread-specific data, then discard any leftovers.  */
static void
destroy_thread_keys (struct TaskPPC *task)
{
  if (__atomic_load_n (&keystore_once.data1, __ATOMIC_ACQUIRE) != 1
      || !keystore)
    return;

  ObtainSemaphorePPC (&keystore->sem);
  enum { destructor_iterations = 4 };
  for (int pass = 0; pass <= destructor_iterations; ++pass)
    {
      int count = keystore->num_key_entries;
      int called = 0;
      for (int i = 0; i < count; ++i)
	{
	  keyentry_t **link = &keystore->keys[i].first;
	  while (*link && (*link)->task != task)
	    link = &(*link)->next;
	  if (!*link)
	    continue;

	  keyentry_t *entry = *link;
	  *link = entry->next;
	  const void *data = entry->data;
	  void (*destroy) (void *) = keystore->keys[i].destroy;
	  free_shared (entry, sizeof (*entry));
	  if (pass < destructor_iterations && data && destroy)
	    {
	      ReleaseSemaphorePPC (&keystore->sem);
	      destroy ((void *) data);
	      ObtainSemaphorePPC (&keystore->sem);
	      called = 1;
	    }
	}
      if (!called)
	break;
    }
  ReleaseSemaphorePPC (&keystore->sem);
}

/* Caller holds threadstore->sem and owns the last reference.  */
static void
remove_threadentry (threadentry_t *thr)
{
  threadentry_t **link = &threadstore->threads;
  while (*link != thr)
    link = &(*link)->next;
  *link = thr->next;
  free_shared (thr, sizeof (*thr));
}

static int
__gthread_entry (STRPTR args UNUSED, LONG length UNUSED, APTR execbase UNUSED)
{
  /* Wait for the parent to publish our entry.  */
  while (!(WaitPPC (SIGBREAKF_CTRL_F) & SIGBREAKF_CTRL_F))
    ;
  struct TaskPPC *task = FindTaskPPC (NULL);
  threadentry_t *thr = (threadentry_t *) task->tp_Task.tc_UserData;
  alloc_cond_signal (thr);
  void *result = thr->entry (thr->args);
  destroy_thread_keys (task);

  /* Publish both fields under the same lock used by join and detach.
     Clear the task pointer before WarpOS can recycle it.  */
  ObtainSemaphorePPC (&threadstore->sem);
  task->tp_Task.tc_UserData = NULL;
  thr->process = NULL;
  thr->result = result;
  thr->finished = 1;
  if (thr->detached)
    remove_threadentry (thr);
  ReleaseSemaphorePPC (&threadstore->sem);
  return 0;
}

int
__gthread_create (__gthread_t *thread, void *(*func) (void*), void *args)
{
  threadentry_t *threadentry;
  struct TagItem tags[5];

  /* Initialize our private threadstore, but only once */
  __gthread_once (&threadstore_once, init_threadstore);

  /* The first thread is about to start.  What the threads share must belong
     to the task that is here now, so do not leave it to them.  */
  __gthread_once (&keystore_once, init_keystore);

  if (!threadstore || !keystore)
    return ENOMEM;

  if (!(threadentry = __gthread_new_threadentry ()))
    return ENOMEM;

  threadentry->entry = func;
  threadentry->args = args;

  tags[0].ti_Tag = TASKATTR_CODE;                        tags[0].ti_Data = (ULONG)__gthread_entry;
  tags[1].ti_Tag = TASKATTR_NAME;                        tags[1].ti_Data = (ULONG)"gcc thread";
  tags[2].ti_Tag = TASKATTR_STACKSIZE;                   tags[2].ti_Data = 100000;
  tags[3].ti_Tag = TASKATTR_INHERITR2;                   tags[3].ti_Data = TRUE;
  tags[4].ti_Tag = TAG_DONE;                             tags[4].ti_Data = 0;

  threadentry->process = CreateTaskPPC (tags);
  if (!threadentry->process)
    {
      free_shared (threadentry, sizeof (*threadentry));
      return EAGAIN;
    }

  ObtainSemaphorePPC (&threadstore->sem);
  threadentry->next = threadstore->threads;
  threadstore->threads = threadentry;
  threadentry->process->tp_Task.tc_UserData = threadentry;
  ReleaseSemaphorePPC (&threadstore->sem);

  /* The child can detach itself and finish before SignalPPC returns.  */
  *thread = threadentry->id;
  SignalPPC (threadentry->process, SIGBREAKF_CTRL_F);
  return 0;
}

static threadentry_t *find_threadentry_by_process (struct TaskPPC *process)
{
  threadentry_t *thr;
  if (!threadstore)
    return NULL;
  thr = threadstore->threads;
  while (thr)
    {
      if (thr->process == process)
	  break;
      thr = thr->next;
    }
  return thr;
}

static threadentry_t *find_threadentry_by_id (__gthread_t id)
{
  threadentry_t *thr;
  if (!threadstore)
    return NULL;
  thr = threadstore->threads;
  while (thr)
    {
      if (thr->id == id)
	  break;
      thr = thr->next;
    }
  return thr;
}

int
__gthread_join (__gthread_t thread, void **value_ptr)
{
  __gthread_once (&threadstore_once, init_threadstore);
  if (!threadstore)
    return ENOMEM;

  ObtainSemaphorePPC (&threadstore->sem);
  threadentry_t *thr = find_threadentry_by_id (thread);
  int error = 0;
  if (!thr)
    error = ESRCH;
  else if (thr->external || thr->detached)
    error = EINVAL;
  /* A worker can try to join itself after its parent has claimed it.  */
  else if (thr->process == FindTaskPPC (NULL))
    error = EDEADLK;
  else if (thr->joining)
    error = EINVAL;

  if (error)
    {
      ReleaseSemaphorePPC (&threadstore->sem);
      return error;
    }

  /* Claim the entry before dropping the lock while the worker runs.  */
  thr->joining = 1;
  while (!thr->finished)
    {
      ReleaseSemaphorePPC (&threadstore->sem);
      WaitTime (0, 1000);
      ObtainSemaphorePPC (&threadstore->sem);
    }
  if (value_ptr)
    *value_ptr = thr->result;
  remove_threadentry (thr);
  ReleaseSemaphorePPC (&threadstore->sem);
  return 0;
}

int
__gthread_detach (__gthread_t thread)
{
  __gthread_once (&threadstore_once, init_threadstore);
  if (!threadstore)
    return ENOMEM;

  ObtainSemaphorePPC (&threadstore->sem);
  threadentry_t *thr = find_threadentry_by_id (thread);
  if (!thr || thr->external || thr->detached || thr->joining)
    {
      int error = thr ? EINVAL : ESRCH;
      ReleaseSemaphorePPC (&threadstore->sem);
      return error;
    }
  if (thr->finished)
    remove_threadentry (thr);
  else
    thr->detached = 1;
  ReleaseSemaphorePPC (&threadstore->sem);
  return 0;
}

int
__gthread_equal (__gthread_t t1, __gthread_t t2)
{
  return t1 == t2;
}

/* The calling thread's entry stays live until it returns, but a
   concurrent join can remove another node during the traversal.  */
static threadentry_t *
current_threadentry (void)
{
  __gthread_once (&threadstore_once, init_threadstore);
  if (!threadstore)
    return NULL;

  ObtainSemaphoreSharedPPC (&threadstore->sem);
  threadentry_t *thr = find_threadentry_by_process (FindTaskPPC (NULL));
  ReleaseSemaphorePPC (&threadstore->sem);
  return thr;
}

/* A program started from a shell runs on the process of that shell, and
   WarpOS copies the signal allocation of the main thread's task to it.
   So give the signal of the thread that exits the program back.  The
   tasks of the other threads end with their signals.  */
static void
free_cond_signal_at_exit (void)
{
  if (__atomic_load_n (&threadstore_once.data1, __ATOMIC_ACQUIRE) != 1
      || !threadstore)
    return;

  ObtainSemaphorePPC (&threadstore->sem);
  threadentry_t *thr = find_threadentry_by_process (FindTaskPPC (NULL));
  if (thr && thr->cond_signal)
    {
      FreeSignalPPC (__builtin_ctzl (thr->cond_signal));
      thr->cond_signal = 0;
    }
  ReleaseSemaphorePPC (&threadstore->sem);
}

/* The startup code runs the .fini entries from the highest priority down.
   Newlib runs the atexit functions and the static destructors, which can
   still wait on a condition, at 210.  */
static void *const fini_cond_signal[2] __attribute__ ((section (".fini"), used))
  = { (void *) free_cond_signal_at_exit, (void *) 200 };

__gthread_t
__gthread_self (void)
{
  threadentry_t *thr = current_threadentry ();
  return thr ? thr->id : -1;
}

/* A gthread-created task already has an entry.  Register other tasks
   before libobjc tries to acquire its runtime mutex.  The caller owns
   the task and must unregister it before WarpOS recycles its address.

   FIXME: Only tasks started by __gthread_create call destroy_thread_keys
   on exit.  Other tasks leave their key values and emulated TLS behind,
   even after objc_thread_remove.  A new task at the same address can
   inherit those values.  Use gthread or std::thread for tasks that
   need TLS.  */
int
__gthread_objc_thread_add (void)
{
  if (current_threadentry ())
    return 0;
  if (!threadstore)
    return -1;

  threadentry_t *thr = __gthread_new_threadentry ();
  if (!thr)
    return -1;
  alloc_cond_signal (thr);
  thr->process = FindTaskPPC (NULL);
  thr->external = 1;
  ObtainSemaphorePPC (&threadstore->sem);
  thr->next = threadstore->threads;
  threadstore->threads = thr;
  ReleaseSemaphorePPC (&threadstore->sem);
  return 0;
}

void
__gthread_objc_thread_remove (void)
{
  threadentry_t *thr = current_threadentry ();
  if (thr)
    {
      thr->objc_data = NULL;
      if (thr->external)
	{
	  /* The task lives on, so give its signal back.  */
	  if (thr->cond_signal)
	    FreeSignalPPC (__builtin_ctzl (thr->cond_signal));
	  ObtainSemaphorePPC (&threadstore->sem);
	  remove_threadentry (thr);
	  ReleaseSemaphorePPC (&threadstore->sem);
	}
    }
}

/* Only the current task accesses its own libobjc slot.  */
int
__gthread_objc_thread_set_data (void *value)
{
  threadentry_t *thr = current_threadentry ();
  if (!thr)
    return -1;
  thr->objc_data = value;
  return 0;
}

void *
__gthread_objc_thread_get_data (void)
{
  threadentry_t *thr = current_threadentry ();
  return thr ? thr->objc_data : NULL;
}

int
__gthread_yield (void)
{
  /* WarpOS has no call that only gives up the processor.  SetTaskPriPPC on
     the running task makes the scheduler look again, but a ready task of
     the same priority still waits until the time slice is used up, unless
     it is atomic.  A loop around that keeps the processor busy, so sleep
     for 1 ms.  */
  WaitTime (0, 1000);
  return 0;
}
/******************************************************************************/

/* Caller holds threadstore->sem and the entry is still queued.  */
static void
unlink_cond_waiter (threadentry_t *thr)
{
  threadentry_t *next = thr->next_in_cond_wait_list;
  *thr->wait_link = next;
  if (next)
    next->wait_link = thr->wait_link;
  thr->wait_link = NULL;
  thr->next_in_cond_wait_list = NULL;
}

/* A signal can dequeue us after WaitTime expires, while we reacquire
   the mutex.  In that case the signal wins and the condition itself
   may already have been destroyed.  Otherwise unlink our own entry,
   including on spurious wakes, before the next wait can start.  */
static int
finish_cond_wait (threadentry_t *thr, int result)
{
  ObtainSemaphorePPC (&threadstore->sem);
  if (thr->wait_link)
    unlink_cond_waiter (thr);
  else
    result = 0;
  SetSignalPPC (0L, thr->cond_signal);
  ReleaseSemaphorePPC (&threadstore->sem);
  return result;
}

int
__gthread_cond_init (__gthread_cond_t *cond)
{
  memset(cond, 0, sizeof(*cond));
  return 0;
}

int
__gthread_cond_signal (__gthread_cond_t *__cond)
{
  __internal_gthread_cond_t *cond = (__internal_gthread_cond_t *)__cond;
  threadentry_t *thr;

  __gthread_once (&threadstore_once, init_threadstore);
  if (!threadstore)
    return ENOMEM;

  /* Most of the time, we are called with the same mutex being locked that is
   * supplied to __gthread_cond_wait(). However,  most of the time is not always,
   * so we have to make the lists manipulation atomic on our own.
   */
  ObtainSemaphorePPC (&threadstore->sem);

  if ((thr = cond->u.i.first_in_cond_wait_list))
    {
      unlink_cond_waiter (thr);
      SignalPPC (thr->process, thr->cond_signal);
    }

  ReleaseSemaphorePPC (&threadstore->sem);

  return 0;
}

int
__gthread_cond_broadcast (__gthread_cond_t *__cond)
{
  /* Initialize our private threadstore, but only once */
  __gthread_once (&threadstore_once, init_threadstore);

  __internal_gthread_cond_t *cond = (__internal_gthread_cond_t *)__cond;
  threadentry_t *thr;

  if (!threadstore)
    return ENOMEM;

  /* See __gthread_cond_signal() */
  ObtainSemaphorePPC (&threadstore->sem);

  while ((thr = cond->u.i.first_in_cond_wait_list))
    {
      unlink_cond_waiter (thr);
      SignalPPC (thr->process, thr->cond_signal);
    }

  ReleaseSemaphorePPC (&threadstore->sem);

  return 0;
}

/**
 * Prepare cond_wait.
 */
static void
__gthread_cond_wait_prepare (threadentry_t *self_thr, __internal_gthread_cond_t *cond, __gthread_mutex_t *mutex)
{
  /* Enqueue us into this thread's dedicated cond wait list */
  ObtainSemaphorePPC (&threadstore->sem);
  threadentry_t *head = cond->u.i.first_in_cond_wait_list;
  self_thr->next_in_cond_wait_list = head;
  if (head)
    head->wait_link = &self_thr->next_in_cond_wait_list;
  self_thr->wait_link = &cond->u.i.first_in_cond_wait_list;
  cond->u.i.first_in_cond_wait_list = self_thr;

  /* Along the way, clear our signal to avoid spurious wakeups */
  SetSignalPPC (0L, self_thr->cond_signal);

  ReleaseSemaphorePPC (&threadstore->sem);

  __gthread_mutex_unlock (mutex);
}

/* Number of microseconds between two looks at a condition by a thread
   that has no signal.  */
#define __GTHREAD_COND_POLL_SLICE 1000

/* Stand in for a wait by a thread that has no signal.  libstdc++ ignores
   an error from a condition wait, so its caller would test its predicate
   again and again with the mutex locked, and no thread could make it true.
   Unlock the mutex for a while and let the caller see a spurious wakeup.  */
static void
poll_cond_wait (__gthread_mutex_t *mutex, ULONG usec)
{
  __gthread_mutex_unlock (mutex);
  if (usec)
    WaitTime (0L, usec);
  __gthread_mutex_lock (mutex);
}

int
__gthread_cond_wait (__gthread_cond_t *__cond, __gthread_mutex_t *mutex)
{
  __internal_gthread_cond_t *cond = (__internal_gthread_cond_t *)__cond;
  threadentry_t *self_thr = current_threadentry ();

  if (!self_thr || !self_thr->cond_signal)
    {
      poll_cond_wait (mutex, __GTHREAD_COND_POLL_SLICE);
      return 0;
    }

  ULONG mask = self_thr->cond_signal;

  __gthread_cond_wait_prepare (self_thr, cond, mutex);

  while (!(WaitPPC (mask) & mask))
    ;
  __gthread_mutex_lock (mutex);
  return finish_cond_wait (self_thr, 0);
}

int
__gthread_cond_wait_recursive (__gthread_cond_t *__cond,
			       __gthread_recursive_mutex_t *__mutex)
{
  /* Every recursive mutex operation in this file forwards to its plain
   * counterpart, so the wait does the same.
   *
   * Caveat: __gthread_mutex_unlock() drops exactly one level, so if the
   * caller holds the mutex more than once the semaphore stays obtained for
   * the duration of the wait and a signaller needing it would block.
   * libstdc++ holds it once for a condition wait, which is the case this
   * covers.
   */
  return __gthread_cond_wait (__cond, (__gthread_mutex_t *) __mutex);
}

int
__gthread_cond_timedwait (__gthread_cond_t *__cond,
			  __gthread_mutex_t *mutex,
			  const __gthread_time_t *abs_timeout)
{
  uint32_t sigs;
  __internal_gthread_cond_t *cond = (__internal_gthread_cond_t *)__cond;
  threadentry_t *self_thr = current_threadentry ();

  /* Read the clock before another thread can signal us.  That is a call
     to the 68k side, which waits for every allocated signal and passes
     those that arrive on to the 68k process.  */
  ULONG timer = __gthread_wait_usec (abs_timeout);

  if (!self_thr || !self_thr->cond_signal)
    {
      ULONG slice = timer < __GTHREAD_COND_POLL_SLICE
		    ? timer : __GTHREAD_COND_POLL_SLICE;
      poll_cond_wait (mutex, slice);
      return slice == timer ? ETIMEDOUT : 0;
    }

  ULONG mask = self_thr->cond_signal;

  __gthread_cond_wait_prepare (self_thr, cond, mutex);

  sigs = timer ? WaitTime (mask, timer) : 0;
  __gthread_mutex_lock (mutex);
  return finish_cond_wait (self_thr, sigs & mask ? 0 : ETIMEDOUT);
}

int
__gthread_cond_destroy (__gthread_cond_t *__cond UNUSED)
{
  return 0;
}

#ifdef __cplusplus
}
#endif
