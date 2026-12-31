/**
 * This is the native implementation of gcc threads abstraction. The advantage
 * over the pthreads one is that no pthreads.library is needed.
 *
 * (c) 2018 by Sebastian Bauer
 */
#define __NOLIBBASE__
#define __NOGLOBALIFACE__

#include "gthr-amigaos.h"

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <sys/time.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/timer.h>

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
    __gthread_once_t gonce;
    struct
    {
      char done;
      char started;
    } i;
  } u;
} __internal_gthread_once_t;

typedef struct
{
  union
  {
    __gthread_mutex_t gmutex;
    struct
    {
      struct SignalSemaphore sem;
      uint8_t recursive;
      uint8_t acquired;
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

#include "gthr-amigaos-asserts.h"

/******************************************************************************/

static struct ExecIFace *iexec = 0;

static __gthread_once_t libs_once = __GTHREAD_ONCE_INIT;

/**
 * Cache the main Exec interface.
 */
static void init_libs(void)
{
  struct ExecBase *SysBase = *(struct ExecBase **)4;
  iexec = (struct ExecIFace *)SysBase->MainInterface;
}

/* Only process creation and blocking waits need DOS.  Keep the reference
   local to the operation, since a later destructor can still use threads.  */
static struct DOSIFace *
open_dos (void)
{
  struct Library *base = iexec->OpenLibrary ("dos.library", 0);
  if (!base)
    return NULL;

  struct DOSIFace *dos = (struct DOSIFace *)
    iexec->GetInterface (base, "main", 1, NULL);
  if (!dos)
    iexec->CloseLibrary (base);
  return dos;
}

static void
close_dos (struct DOSIFace *dos)
{
  struct Library *base = dos->Data.LibBase;
  iexec->DropInterface ((struct Interface *) dos);
  iexec->CloseLibrary (base);
}

/******************************************************************************/

/* We keep the entries of each key organized as a single linked list */
struct threadentry
{
  struct threadentry *next;

  struct Process *process;
  int id;

  struct MsgPort *timer_port;
  struct TimeRequest *timer_io;
  struct ITimer *itimer;

  /* The task that is going to join us */
  struct Task *joiner_task;

  /* The call to entry() has already been returned */
  int finished;

  /* Valid if finished is set */
  void *result;

  /* Thread is detached (and cannot be joined) */
  int detached;

  void *(*entry) (void*);
  void *args;

  /* The creator's r2 and r13, which -mbaserel and -msdata code address
   * data relative to.  A new process starts with neither set up.
   */
  void *r2;
  void *r13;

  /* The next thread in the condition wait list. A thread can only be in one
   * cond wait list so we can embed the linking in this structure.
   */
  struct threadentry *next_in_cond_wait_list;
  /* Address of the link to this entry, or NULL once dequeued.  */
  struct threadentry **cond_wait_link;
};

typedef struct threadentry threadentry_t;

typedef struct
{
  struct SignalSemaphore sem;

  /* Singlely-linked list of threads */
  threadentry_t *threads;

  int next_thread_id;
} threadstore_t;

/******************************************************************************/

static void
__gthread_close_timer(threadentry_t *thr);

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

int
__gthread_once (__gthread_once_t *__once, void (*__func) (void))
{
  __internal_gthread_once_t *once = (__internal_gthread_once_t *)__once;

  if (__once == NULL || __func == NULL)
    return EINVAL;

  /* Return only once __func has completed, also when another thread runs
   * it.  If __func throws, __gthread_once_unlock clears the started flag
   * and a waiting thread takes over.
   */
  while (!__atomic_load_1(&once->u.i.done, __ATOMIC_SEQ_CST))
    {
      if (!__atomic_test_and_set(&once->u.i.started, __ATOMIC_SEQ_CST))
        {
          /* Started flag was not set so call func now */
          __func();

          /* Remember that we are done now. And make all effects prior to this
           * store visible to all the other clients that will read that we are
           * actually done.
           */
          __atomic_store_1(&once->u.i.done, 1, __ATOMIC_SEQ_CST);
          break;
        }

      /* Allow the other thread to progress quickly but iexec may be not available */
      struct ExecBase *SysBase = *(struct ExecBase **)4;
      struct ExecIFace *ie = (struct ExecIFace *)SysBase->MainInterface;
      ie->Reschedule();
    }

  return 0;
}

void __gthread_once_unlock(__gthread_once_t *__once)
{
  __internal_gthread_once_t *once = (__internal_gthread_once_t *)__once;
  __atomic_store_1(&once->u.i.started, 0, __ATOMIC_SEQ_CST);
}

/******************************************************************************/

/* We keep the entries of each key organized as a single linked list */
struct keyentry
{
  struct keyentry *next;
  struct Task *task;
  const void *data;
};

typedef struct keyentry keyentry_t;

struct key
{
  keyentry_t *first;
  void (*destroy) (void *);
  /* -1 for a live key, otherwise the next reusable slot.  */
  int next_free;
};

typedef struct
{
  struct SignalSemaphore sem;

  /* Each key is a single slot */
  struct key *keys;

  /* Number of initialized slots, including deleted keys.  */
  int num_key_entries;

  /* How many keys are allocated in total */
  int num_key_entries_allocated;

  /* Pool from which all key entries are allocated */
  APTR keyentry_pool;

  /* The free list ends at num_key_entries, the next unused slot.  */
  int first_free;
} keystore_t;

static keystore_t *keystore;
static __gthread_once_t keystore_once = __GTHREAD_ONCE_INIT;

/* How often a thread's key destructors are run while they set new values,
 * as PTHREAD_DESTRUCTOR_ITERATIONS.
 */
#define GTHREAD_DESTRUCTOR_ITERATIONS 4

/**
 * Initialize our keystore.
 */
static void init_keystore(void)
{
  keystore_t *ks;

  if (!(ks = (keystore_t *)iexec->AllocVec (sizeof(*ks), MEMF_CLEAR)))
    return;
  iexec->InitSemaphore(&ks->sem);

  if (!(ks->keyentry_pool = iexec->AllocSysObjectTags (ASOT_ITEMPOOL, ASOITEM_ItemSize, sizeof(keyentry_t), TAG_DONE)))
    {
      iexec->FreeVec (ks);
      return;
    }

  /* Publish it only when it is complete: __gthread_entry reads keystore
   * without going through keystore_once.
   */
  __atomic_store_n(&keystore, ks, __ATOMIC_RELEASE);
}

int __gthread_key_create (__gthread_key_t *__key, void (*destroy) (void *))
{
  struct key *slot;

  /* Initialize libs */
  __gthread_once (&libs_once, init_libs);

  /* Initialize our private keystore, but only once */
  __gthread_once (&keystore_once, init_keystore);

  if (!keystore)
    return ENOMEM;

  iexec->ObtainSemaphore (&keystore->sem);
  if (keystore->first_free == keystore->num_key_entries_allocated)
    {
      struct key *new_keys;
      int new_num_key_entries_allocated = keystore->num_key_entries_allocated * 2 + 4;

      if (!(new_keys = (struct key *)iexec->AllocVec (sizeof(*new_keys) * new_num_key_entries_allocated, 0)))
        {
          iexec->ReleaseSemaphore (&keystore->sem);
          return ENOMEM;
        }
      if (keystore->keys)
        {
          memcpy (new_keys, keystore->keys, keystore->num_key_entries * sizeof(*new_keys));
          iexec->FreeVec (keystore->keys);
        }
      keystore->keys = new_keys;
      keystore->num_key_entries_allocated = new_num_key_entries_allocated;
    }

  __key->id = keystore->first_free;
  slot = &keystore->keys[__key->id];
  if (keystore->first_free == keystore->num_key_entries)
    keystore->first_free = ++keystore->num_key_entries;
  else
    keystore->first_free = slot->next_free;
  slot->next_free = -1;
  slot->first = NULL;
  slot->destroy = destroy;

  iexec->ReleaseSemaphore (&keystore->sem);
  return 0;
}

/* Called with the keystore semaphore held.  */
static int
key_is_live (__gthread_key_t key)
{
  return (key.id < (unsigned int) keystore->num_key_entries
	  && keystore->keys[key.id].next_free == -1);
}

int
__gthread_key_delete (__gthread_key_t __key)
{
  struct key *slot;

  if (!__atomic_load_n (&keystore, __ATOMIC_ACQUIRE))
    return EINVAL;

  iexec->ObtainSemaphore (&keystore->sem);
  if (!key_is_live (__key))
    {
      iexec->ReleaseSemaphore (&keystore->sem);
      return EINVAL;
    }

  /* Deleting a key frees the associations for every task.  The values
     belong to the caller and deletion must not run their destructor.  */
  slot = &keystore->keys[__key.id];
  while (slot->first)
    {
      keyentry_t *entry = slot->first;
      slot->first = entry->next;
      iexec->ItemPoolFree (keystore->keyentry_pool, entry);
    }
  slot->destroy = NULL;
  slot->next_free = keystore->first_free;
  keystore->first_free = __key.id;

  iexec->ReleaseSemaphore (&keystore->sem);
  return 0;
}

/**
 * Find the key entry that corresponds to id and task.
 *
 * @return the key entry or NULL.
 */
static keyentry_t *find_keyentry (int id, struct Task *task)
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
  struct Task *this_task;
  void *value = NULL;

  if (!__atomic_load_n (&keystore, __ATOMIC_ACQUIRE))
    return NULL;

  this_task = iexec->FindTask (NULL);
  iexec->ObtainSemaphoreShared (&keystore->sem);
  if (key_is_live (__key))
    {
      keyentry_t *entry = find_keyentry (__key.id, this_task);
      if (entry)
	value = (void *) entry->data;
    }
  iexec->ReleaseSemaphore (&keystore->sem);
  return value;
}

int
__gthread_setspecific (__gthread_key_t __key, const void *__v)
{
  struct Task *this_task;
  keyentry_t *entry;

  if (!__atomic_load_n (&keystore, __ATOMIC_ACQUIRE))
    return EINVAL;

  this_task = iexec->FindTask (NULL);
  iexec->ObtainSemaphore (&keystore->sem);
  if (!key_is_live (__key))
    {
      iexec->ReleaseSemaphore (&keystore->sem);
      return EINVAL;
    }
  if (!(entry = find_keyentry(__key.id, this_task)))
    {
      /* Specific not found for this task, allocate a new entry */
      if (!(entry = (keyentry_t *)iexec->ItemPoolAlloc(keystore->keyentry_pool)))
        {
          iexec->ReleaseSemaphore (&keystore->sem);
          return ENOMEM;
        }
      entry->task = this_task;
      /* entry->data will be set in the following */
      entry->next = keystore->keys[__key.id].first;
      keystore->keys[__key.id].first = entry;
    }
  entry->data = __v;
  iexec->ReleaseSemaphore (&keystore->sem);
  return 0;
}

/******************************************************************************/

int
__gthread_mutex_destroy (__gthread_mutex_t *__mutex UNUSED)
{
  return 0;
}

int
__gthread_mutex_init (__gthread_mutex_t *__mutex)
{
  __internal_gthread_mutex_t *mx = (__internal_gthread_mutex_t *)__mutex;

  /* Initialize libs */
  __gthread_once (&libs_once, init_libs);

  iexec->InitSemaphore (&mx->u.i.sem);
  mx->u.i.recursive = 0;
  mx->u.i.acquired = 0;
  return 0;
}

int
__gthread_mutex_lock (__gthread_mutex_t *__mutex)
{
  __internal_gthread_mutex_t *mx = (__internal_gthread_mutex_t *)__mutex;

  /* Initialize libs */
  __gthread_once (&libs_once, init_libs);

  iexec->ObtainSemaphore (&mx->u.i.sem);
  if (!mx->u.i.recursive && mx->u.i.acquired)
    {
      /* Deadlock */
      iexec->DebugPrintF("threadimpl: non-recursive mutex_lock() called twice on the same thread.\n");
      iexec->ReleaseSemaphore (&mx->u.i.sem);
      return EBUSY;
    }
  mx->u.i.acquired++;
  return 0;
}

int
__gthread_mutex_trylock (__gthread_mutex_t *__mutex)
{
  __internal_gthread_mutex_t *mx = (__internal_gthread_mutex_t *)__mutex;

  /* Initialize libs */
  __gthread_once (&libs_once, init_libs);

  if (iexec->AttemptSemaphore (&mx->u.i.sem))
    {
      if (!mx->u.i.recursive && mx->u.i.acquired)
        {
          iexec->ReleaseSemaphore (&mx->u.i.sem);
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

  /* Initialize libs */
  __gthread_once (&libs_once, init_libs);

  mx->u.i.acquired--;
  iexec->ReleaseSemaphore (&mx->u.i.sem);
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

/* exec semaphores have no timed obtain, so poll until the deadline,
   sleeping a tick (1/50 s) between attempts.  */
int
__gthread_mutex_timedlock (__gthread_mutex_t *__mutex,
			   const __gthread_time_t *abs_timeout)
{
  struct timeval now;
  struct DOSIFace *idos = NULL;
  int err = 0;

  while (__gthread_mutex_trylock (__mutex))
    {
      gettimeofday (&now, 0);
      if (now.tv_sec > abs_timeout->seconds
	  || (now.tv_sec == abs_timeout->seconds
	      && now.tv_usec * 1000L >= abs_timeout->nanoseconds))
	{
	  err = ETIMEDOUT;
	  break;
	}
      if (!idos && !(idos = open_dos ()))
	return EAGAIN;
      idos->Delay (1);
    }
  if (idos)
    close_dos (idos);
  return err;
}

int
__gthread_recursive_mutex_timedlock (__gthread_recursive_mutex_t *__mutex,
				     const __gthread_time_t *abs_timeout)
{
  return __gthread_mutex_timedlock ((__gthread_mutex_t *)__mutex, abs_timeout);
}

/******************************************************************************/

static threadstore_t *threadstore;
static __gthread_once_t threadstore_once = __GTHREAD_ONCE_INIT;

/**
 * Allocate data structure for a new thread and prepare it with
 * a new id.
 */
static threadentry_t *__gthread_new_threadentry (void)
{
  threadentry_t *thr;
  int thr_id;

  /* Initialize libs */
  __gthread_once (&libs_once, init_libs);

  if (!(thr = (threadentry_t *)iexec->AllocVec (sizeof (*thr), MEMF_CLEAR)))
    return NULL;

  iexec->ObtainSemaphore (&threadstore->sem);
  thr_id = threadstore->next_thread_id++;
  iexec->ReleaseSemaphore (&threadstore->sem);

  thr->id = thr_id;

  return thr;
}

/**
 * Initialize our threadstore.
 */
static void init_threadstore (void)
{
  threadentry_t *thr;

  /* Initialize libs */
  __gthread_once (&libs_once, init_libs);

  if (!(threadstore = (threadstore_t *)iexec->AllocVec (sizeof(*threadstore), MEMF_CLEAR)))
    return;
  iexec->InitSemaphore (&threadstore->sem);
  /* Zero denotes a default-constructed std::thread::id.  */
  threadstore->next_thread_id = 1;

  /* Create thread structure for this thread (aka root thread) */
  if (!(thr = __gthread_new_threadentry ()))
    goto bailout;
  thr->process = (struct Process*)iexec->FindTask(NULL);

  threadstore->threads = thr;
  return;
bailout:
  if (threadstore)
    iexec->FreeVec (threadstore);
  threadstore = NULL;
}

/* Called with threadstore->sem held by the last owner of THR.  */
static void
remove_threadentry (threadentry_t *thr)
{
  threadentry_t **link = &threadstore->threads;
  while (*link != thr)
    link = &(*link)->next;
  *link = thr->next;
  iexec->FreeVec (thr);
}

static int __gthread_entry(STRPTR args UNUSED, int32 length UNUSED, APTR execbase UNUSED)
{
  struct Task *task;
  threadentry_t *thr;
  keystore_t *ks;
  int i;

  /* Initialize libs */
  __gthread_once (&libs_once, init_libs);

  task = iexec->FindTask (NULL);
  thr = (threadentry_t *)((struct Process*)task)->pr_Task.tc_UserData;

  /* Wait for the parent task to enqueue the process in the global list */
  while (!(iexec->Wait (SIGBREAKF_CTRL_F) & SIGBREAKF_CTRL_F));

  /* Set up the creator's data base registers for the thread function and
   * the key destructors.  This file is compiled without -mbaserel and
   * -msdata, so it does not use them itself.
   */
  __asm__ volatile ("mr 2,%0\n\tmr 13,%1" : : "r" (thr->r2), "r" (thr->r13));

  thr->result = thr->entry(thr->args);

  /* Invoke destructors of all non-NULL thread specifics.  There is no
   * keystore if no key was ever created.  Read it once: another thread
   * can create the first key meanwhile.
   */
  ks = __atomic_load_n(&keystore, __ATOMIC_ACQUIRE);
  if (ks)
    {
      int iter, again;

      iexec->ObtainSemaphore (&ks->sem);

      /* As with pthread keys, clear each value before passing it to its
       * destructor, call the destructor without holding the semaphore, and
       * repeat a few times while destructors set new values.
       */
      for (iter = 0; iter < GTHREAD_DESTRUCTOR_ITERATIONS; iter++)
        {
          again = 0;
          for (i = 0; i < ks->num_key_entries; i++)
            {
              void (*destroy)(void *);
              keyentry_t *key;
              void *data;

              if (!(destroy = ks->keys[i].destroy))
                continue;

              if (!(key = find_keyentry (i, task)) || !key->data)
                continue;

              data = (void *)key->data;
              key->data = NULL;
              iexec->ReleaseSemaphore (&ks->sem);
              destroy (data);
              iexec->ObtainSemaphore (&ks->sem);
              again = 1;
            }
          if (!again)
            break;
        }

      /* Free this task's entries.  Left in place, they would be found by
       * a later thread that gets the same Task address.
       */
      for (i = 0; i < ks->num_key_entries; i++)
        {
          keyentry_t **link = &ks->keys[i].first;

          while (*link)
            {
              keyentry_t *key = *link;

              if (key->task == task)
                {
                  *link = key->next;
                  iexec->ItemPoolFree (ks->keyentry_pool, key);
                }
              else
                link = &key->next;
            }
        }

      iexec->ReleaseSemaphore (&ks->sem);
    }

  __gthread_close_timer (thr);

  /* A detached thread owns its record until it finishes.  Otherwise
     leave the result for join or a later detach, but forget the task
     address now since DOS may reuse it.  */
  if (task->tc_UserData == thr)
    task->tc_UserData = NULL;
  iexec->ObtainSemaphore (&threadstore->sem);
  thr->process = NULL;
  if (thr->detached)
    remove_threadentry (thr);
  else
    __atomic_store_n (&thr->finished, 1, __ATOMIC_RELEASE);
  iexec->ReleaseSemaphore (&threadstore->sem);
  return 0;
}

int
__gthread_create (__gthread_t *thread, void *(*func) (void*), void *args)
{
  threadentry_t *threadentry;

  /* Initialize libs */
  __gthread_once (&libs_once, init_libs);

  /* Initialize our private threadstore, but only once */
  __gthread_once (&threadstore_once, init_threadstore);

  if (!threadstore)
    return ENOMEM;

  if (!(threadentry = __gthread_new_threadentry ()))
    return ENOMEM;

  threadentry->entry = func;
  threadentry->args = args;
  __asm__ ("mr %0,2\n\tmr %1,13" : "=r" (threadentry->r2), "=r" (threadentry->r13));

  struct DOSIFace *idos = open_dos ();
  if (!idos)
    {
      iexec->FreeVec (threadentry);
      return EAGAIN;
    }
  threadentry->process = idos->CreateNewProcTags (
                NP_Entry, __gthread_entry,
                NP_Child, TRUE,
                NP_UserData, (int32)threadentry,
                NP_Input, idos->Input(),
                NP_Output, idos->Output(),
                NP_Error, idos->ErrorOutput(),
                NP_CloseInput,  FALSE,
                NP_CloseOutput, FALSE,
                NP_CloseError, FALSE,
                TAG_DONE);
  close_dos (idos);

  if (!threadentry->process)
    {
      iexec->FreeVec (threadentry);
      return EAGAIN;
    }

  iexec->ObtainSemaphore (&threadstore->sem);
  threadentry->next = threadstore->threads;
  threadstore->threads = threadentry;
  iexec->ReleaseSemaphore (&threadstore->sem);

  /* The worker can detach itself and finish as soon as we signal it.  */
  *thread = threadentry->id;
  iexec->Signal (&threadentry->process->pr_Task, SIGBREAKF_CTRL_F);
  return 0;
}

static threadentry_t *find_threadentry_by_process (struct Process *process)
{
  threadentry_t *thr;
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
  threadentry_t *thr;
  struct Task *self;
  int err = 0;

  if (!threadstore)
    return ESRCH;

  self = iexec->FindTask (NULL);
  /* Claim the entry before dropping the lock to wait.  Neither detach
     nor another joiner may release it while we read the result.  */
  iexec->ObtainSemaphore (&threadstore->sem);
  thr = find_threadentry_by_id (thread);
  if (!thr)
    err = ESRCH;
  else if (thr->process == (struct Process *) self)
    err = EDEADLK;
  else if (!thr->entry || thr->detached || thr->joiner_task)
    err = EINVAL;
  else
    thr->joiner_task = self;
  iexec->ReleaseSemaphore (&threadstore->sem);
  if (err)
    return err;

  if (!__atomic_load_n (&thr->finished, __ATOMIC_ACQUIRE))
    {
      struct DOSIFace *idos = open_dos ();
      if (!idos)
	{
	  iexec->ObtainSemaphore (&threadstore->sem);
	  thr->joiner_task = NULL;
	  iexec->ReleaseSemaphore (&threadstore->sem);
	  return EAGAIN;
	}
      while (!__atomic_load_n (&thr->finished, __ATOMIC_ACQUIRE))
	idos->Delay (1);
      close_dos (idos);
    }

  if (value_ptr)
    *value_ptr = thr->result;

  iexec->ObtainSemaphore (&threadstore->sem);
  remove_threadentry (thr);
  iexec->ReleaseSemaphore (&threadstore->sem);
  return 0;
}

int
__gthread_detach (__gthread_t thread)
{
  threadentry_t *thr;
  int err = 0;

  if (!threadstore)
    return ESRCH;

  iexec->ObtainSemaphore (&threadstore->sem);
  thr = find_threadentry_by_id (thread);
  if (!thr)
    err = ESRCH;
  else if (!thr->entry || thr->detached || thr->joiner_task)
    err = EINVAL;
  else if (__atomic_load_n (&thr->finished, __ATOMIC_ACQUIRE))
    remove_threadentry (thr);
  else
    thr->detached = 1;
  iexec->ReleaseSemaphore (&threadstore->sem);
  return err;
}

int
__gthread_equal (__gthread_t t1, __gthread_t t2)
{
  return t1 == t2;
}

/* A live thread owns its entry, even after detach.  Only the lookup
   needs to be protected from other threads leaving the list.  */
static threadentry_t *
current_threadentry (void)
{
  threadentry_t *thr;

  __gthread_once (&threadstore_once, init_threadstore);
  if (!threadstore)
    return NULL;

  iexec->ObtainSemaphoreShared (&threadstore->sem);
  thr = find_threadentry_by_process ((struct Process *) iexec->FindTask (NULL));
  iexec->ReleaseSemaphore (&threadstore->sem);
  return thr;
}

__gthread_t
__gthread_self (void)
{
  threadentry_t *thr = current_threadentry ();
  return thr ? thr->id : -1;
}

int
__gthread_yield (void)
{
  /* Initialize libs */
  __gthread_once (&libs_once, init_libs);

  iexec->Reschedule();
  return 0;
}

void
__gthread_close_timer(threadentry_t *thr)
{
  /* Initialize libs */
  __gthread_once (&libs_once, init_libs);

  if (thr->timer_io)
    {
      if (thr->timer_io->Request.io_Device)
        {
          iexec->CloseDevice (&thr->timer_io->Request);
        }
      iexec->FreeSysObject (ASOT_IOREQUEST, thr->timer_io);
      thr->timer_io = NULL;
    }

  if (thr->timer_port)
    {
      iexec->DeleteMsgPort (thr->timer_port);
      thr->timer_port = NULL;
    }
}

static int
__gthread_open_timer(threadentry_t **thr_p)
{
  threadentry_t *thr = current_threadentry ();
  if (!thr)
    return threadstore ? EPERM : ENOMEM;

  /* Only we can open the timer device */
  if (!thr->timer_port)
    {
      if (!(thr->timer_port = iexec->CreateMsgPort ()))
        goto bailout;

      if (!(thr->timer_io = (struct TimeRequest *)iexec->AllocSysObjectTags (ASOT_IOREQUEST,
          ASOIOR_Size, sizeof(struct TimeRequest),
          ASOIOR_ReplyPort, thr->timer_port,
          TAG_END)))
        goto bailout;

      if (iexec->OpenDevice(TIMERNAME, UNIT_MICROHZ, &thr->timer_io->Request, 0))
        goto bailout;
    }

  *thr_p = thr;
  return 0;
bailout:
  __gthread_close_timer(thr);
  return ENOMEM;
}

/**
 * Close the timer of the main task at exit.  __gthread_entry closes the
 * timers of the threads it runs, but the main task does not go through it.
 */
static void __attribute__((destructor))
__gthread_close_main_timer (void)
{
  threadentry_t *thr;

  if (!threadstore)
    return;

  thr = current_threadentry ();
  if (thr)
    __gthread_close_timer (thr);
}

/******************************************************************************/

/* Unlink THR with threadstore->sem held.  A notifier may already have
   removed it, in which case the condition variable can be gone too.  */
static void
__gthread_remove_thread_from_cond_wait_list (threadentry_t *thr)
{
  if (!thr->cond_wait_link)
    return;

  *thr->cond_wait_link = thr->next_in_cond_wait_list;
  if (thr->next_in_cond_wait_list)
    thr->next_in_cond_wait_list->cond_wait_link = thr->cond_wait_link;
  thr->cond_wait_link = NULL;
  thr->next_in_cond_wait_list = NULL;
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

  /* Initialize libs */
  __gthread_once (&libs_once, init_libs);

  /* Initialize our private threadstore, but only once */
  __gthread_once (&threadstore_once, init_threadstore);

  if (!threadstore)
    return ENOMEM;

  /* Most of the time, we are called with the same mutex being locked that is
   * supplied to __gthread_cond_wait(). However,  most of the time is not always,
   * so we have to make the lists manipulation atomic on our own.
   */
  iexec->ObtainSemaphore (&threadstore->sem);

  if ((thr = cond->u.i.first_in_cond_wait_list))
    {
      __gthread_remove_thread_from_cond_wait_list (thr);
      iexec->Signal (&thr->process->pr_Task, SIGF_SINGLE);
    }

  iexec->ReleaseSemaphore (&threadstore->sem);

  return 0;
}

int
__gthread_cond_broadcast (__gthread_cond_t *__cond)
{
  /* Initialize libs */
  __gthread_once (&libs_once, init_libs);

  /* Initialize our private threadstore, but only once */
  __gthread_once (&threadstore_once, init_threadstore);

  if (!threadstore)
    return ENOMEM;

  __internal_gthread_cond_t *cond = (__internal_gthread_cond_t *)__cond;
  threadentry_t *thr;

  /* See __gthread_cond_signal() */
  iexec->ObtainSemaphore (&threadstore->sem);

  while ((thr = cond->u.i.first_in_cond_wait_list))
    {
      __gthread_remove_thread_from_cond_wait_list (thr);
      iexec->Signal (&thr->process->pr_Task, SIGF_SINGLE);
    }

  iexec->ReleaseSemaphore (&threadstore->sem);

  return 0;
}

/**
 * Prepare cond_wait.
 */
static void
__gthread_cond_wait_prepare (threadentry_t *self_thr, __internal_gthread_cond_t *cond, __gthread_mutex_t *mutex)
{
  /* Initialize libs */
  __gthread_once (&libs_once, init_libs);

  /* Enqueue us into this thread's dedicated cond wait list */
  iexec->ObtainSemaphore (&threadstore->sem);
  self_thr->next_in_cond_wait_list = cond->u.i.first_in_cond_wait_list;
  if (self_thr->next_in_cond_wait_list)
    self_thr->next_in_cond_wait_list->cond_wait_link
      = &self_thr->next_in_cond_wait_list;
  self_thr->cond_wait_link = &cond->u.i.first_in_cond_wait_list;
  cond->u.i.first_in_cond_wait_list = self_thr;

  /* Along the way, clear SIGF_SINGLE bit to avoid spurious signals */
  iexec->SetSignal (0L, SIGF_SINGLE);

  iexec->ReleaseSemaphore (&threadstore->sem);

  __gthread_mutex_unlock (mutex);
}

/* SIGF_SINGLE can wake a task without a notification.  Always withdraw
   its entry before returning, even if a timer and a signal arrived
   together.  The caller may immediately wait on a different condition.  */
static int
__gthread_cond_wait_finish (threadentry_t *thr, __gthread_mutex_t *mutex,
			    int timer_fired)
{
  int err;

  iexec->ObtainSemaphore (&threadstore->sem);
  /* A notifier that already removed the waiter wins a concurrent timer.
     A stray SIGF_SINGLE alone is a spurious wake, not a timeout.  */
  err = timer_fired && thr->cond_wait_link ? ETIMEDOUT : 0;
  __gthread_remove_thread_from_cond_wait_list (thr);
  iexec->ReleaseSemaphore (&threadstore->sem);
  __gthread_mutex_lock (mutex);
  return err;
}

int
__gthread_cond_wait (__gthread_cond_t *__cond, __gthread_mutex_t *mutex)
{
  __internal_gthread_cond_t *cond = (__internal_gthread_cond_t *)__cond;
  threadentry_t *self_thr = current_threadentry ();

  if (!self_thr)
    return EINVAL;

  __gthread_cond_wait_prepare (self_thr, cond, mutex);

  /* Wait for a signal */
  while (!(iexec->Wait (SIGF_SINGLE) & SIGF_SINGLE));

  return __gthread_cond_wait_finish (self_thr, mutex, 0);
}

int
__gthread_cond_timedwait (__gthread_cond_t *__cond,
                          __gthread_mutex_t *mutex,
                          const __gthread_time_t *abs_timeout)
{
  __internal_gthread_cond_t *cond = (__internal_gthread_cond_t *)__cond;
  threadentry_t *self_thr;
  uint32_t timer_mask, signals;
  struct timeval tv_now;
  int borrow = 0;
  int err;

  /* Initialize libs */
  __gthread_once (&libs_once, init_libs);

  gettimeofday(&tv_now, 0);

  /* Some timer arithmetics. TODO: Verify this! */
  if (tv_now.tv_usec <= (uint32_t)(abs_timeout->nanoseconds / 1000))
    tv_now.tv_usec = abs_timeout->nanoseconds / 1000 - tv_now.tv_usec;
  else
    {
      tv_now.tv_usec = 1000000 + abs_timeout->nanoseconds / 1000 - tv_now.tv_usec;
      borrow = 1;
    }

  if (tv_now.tv_sec + borrow <= (uint32_t)(abs_timeout->seconds))
    tv_now.tv_sec = abs_timeout->seconds - (tv_now.tv_sec + borrow);
  else
    {
      tv_now.tv_sec = 0;
      tv_now.tv_usec = 1;
    }

  if ((err = __gthread_open_timer (&self_thr)))
    return err;

  self_thr->timer_io->Request.io_Command = TR_ADDREQUEST;
  self_thr->timer_io->Time.Seconds = tv_now.tv_sec;
  self_thr->timer_io->Time.Microseconds = tv_now.tv_usec;
  iexec->SendIO (&self_thr->timer_io->Request);

  __gthread_cond_wait_prepare (self_thr, cond, mutex);

  /* Wait for a signal or a timeout, note that according to
   * some docs we should not wait on other signals when using SIGF_SINGLE,
   * but we do it nonetheless.  */
  timer_mask = 1UL << self_thr->timer_port->mp_SigBit;
  signals = iexec->Wait (SIGF_SINGLE | timer_mask);

  if (!(iexec->CheckIO (&self_thr->timer_io->Request)))
    iexec->AbortIO (&self_thr->timer_io->Request);
  iexec->WaitIO (&self_thr->timer_io->Request);

  return __gthread_cond_wait_finish (self_thr, mutex,
				     (signals & timer_mask) != 0);
}

int
__gthread_cond_wait_recursive (__gthread_cond_t *__cond,
			       __gthread_recursive_mutex_t *__mutex)
{
  /* Recursive and plain mutexes share the representation.  */
  return __gthread_cond_wait (__cond, (__gthread_mutex_t *)__mutex);
}

int
__gthread_cond_destroy (__gthread_cond_t *__cond UNUSED)
{
  return 0;
}

#ifdef __cplusplus
}
#endif
