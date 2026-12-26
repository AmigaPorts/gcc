/* Threads compatibility routines for libgcc2.  */
/* Compile this one with gcc.  */
/* Copyright (C) 1997, 1999, 2000, 2004, 2008, 2009
   Free Software Foundation, Inc.
   Copyright (C) 2016-2026 Harry Sintonen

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

#include "gthr-morphos.h"
#include <string.h>

#ifndef __ATTR_WEAK_ALIAS
#define __ATTR_WEAK_ALIAS(_f_) __attribute__ ((weak, alias (#_f_)))
#endif

#ifndef __ATTR_WEAK
#define __ATTR_WEAK __attribute__ ((weak))
#endif

#ifndef HIDE_EXPORTS
#pragma GCC visibility push(default)
#endif

/*
 * MorphOS threading
 */

#define USE_THREAD_ONLY_SETSPECIFIC 0 /* 1 -> Do not allow __gthread_setspecific for non-thread callers */
#define USE_THREAD_SAFETYNET        1 /* 1 -> Have an atexit function to join all pending threads */

/* Custom SysBase we need for memory, semaphores, etc */
#define USE_INLINE_STDARG
#define __NOLIBBASE__
#include <exec/tasks.h>
#define EXEC_BASE_NAME ABOX_GETTASKSYSBASE
#define __IXEMUL_EXEC_MIXING_ALLOWED

#include <proto/exec.h>
#include <proto/dos.h>
#include <hardware/atomic.h>
#include <exec/memory.h>
#include <exec/semaphores.h>
#include <exec/rawfmt.h>
#include <devices/timer.h>
#include <dos/dostags.h>
#define EXEC_SILENT_BUILD 1
#include <exec/avl.h>
#include <clib/savl_protos.h>
#include <stddef.h>
#include <stdlib.h>
#if USE_THREAD_SAFETYNET
extern struct Library *SocketBase; /* Make unistd.h select() inline not croak */
#include <unistd.h>
#endif
#include <signal.h>
#ifdef __ixemul
#include <workbench/startup.h>
#include <exec/interrupts.h>

#include <stdio.h>
#include <ix.h>

#define SIG_DEF int __omask;
#define SIG_LOCK() __omask = sigsetmask(~0)
#define SIG_UNLOCK() sigsetmask(__omask)
#else
#define SIG_DEF
#define SIG_LOCK() do {} while(0)
#define SIG_UNLOCK() do {} while(0)
#endif

#define _MOS_DEBUG 0
#if _MOS_DEBUG
#define _D(__f, ...) NewRawDoFmt(__f, (APTR (*)(APTR, UBYTE)) RAWFMTFUNC_SERIAL, NULL, __VA_ARGS__)
#else
#define _D(__f, ...) do { } while(0)
#endif

/*
 * Internal
 */

#if USE_THREAD_SAFETYNET
/* Nice hack to avoid a constructor */
static struct MinList threadlist = {
	(struct MinNode *) &threadlist.mlh_Tail, NULL, (struct MinNode *) &threadlist.mlh_Head
};
#endif

typedef struct {
	union {
		struct SignalSemaphore	__sem;
		char _priv[60]; /* __gthread_mutex_t */
	} u;
	int incond;
} __internal_mutex_t;

typedef struct {
	union {
		struct SignalSemaphore __sem;
		char _priv[60];
	} u1;
	union {
		struct MinList __waiters;
		void *_priv[3];
	} u2;
} __internal_cond_t;

struct taskmsg {
	struct Message m;
	struct MsgPort deathport;
	struct MemList *ml;
	struct MinNode node;
#if USE_THREAD_SAFETYNET
	struct Task *task;
#endif
#ifdef __ixemul
	struct user *parent;
	int sigmask;
	struct Message syncmsg;
#endif
	void *(*func)(void *);
	void *args;
	char name[1];
};

/*
 * if task is non-NULL must be called within Forbid()
 */
static struct taskmsg *GetThreadInternal(struct Task *task)
{
	struct taskmsg *msg = NULL;
	NewGetTaskAttrs(task, &msg, sizeof(msg), TASKINFOTYPE_STARTUPMSG, TAG_DONE);
	if(msg == NULL || msg->m.mn_Length != sizeof(*msg) ||
	   msg->m.mn_Node.ln_Name != msg->name) {
		msg = NULL;
	}
	return msg;
}

static inline void newlist(struct MinList *l)
{
	l->mlh_TailPred = (struct MinNode *) l;
	l->mlh_Tail = (struct MinNode *) NULL;
	l->mlh_Head = (struct MinNode *) &l->mlh_Tail;
}
static inline void addtail(struct MinList *l, struct MinNode *n)
{
	struct MinNode *opn;
	opn = l->mlh_TailPred;
	n->mln_Succ = (struct MinNode *) &l->mlh_Tail;
	n->mln_Pred = opn;
	opn->mln_Succ = n;
	l->mlh_TailPred = n;
}
static inline void noderemove(struct MinNode *n)
{
	struct MinNode *pn, *sn;
	pn = n->mln_Pred;
	sn = n->mln_Succ;
	pn->mln_Succ = sn;
	sn->mln_Pred = pn;
}

static inline int SemaphoreIsInvalid(struct SignalSemaphore *sem)
{
	return sem->ss_Link.ln_Type != NT_SIGNALSEM || sem->ss_WaitQueue.mlh_Tail != NULL;
}

/* __gthr_morphos_enable */
__ATTR_WEAK long __gthr_morphos_enable = 1;

int __gthr_morphos_active_p (void)
{
	return __gthr_morphos_enable;
}

/* __gthr_morphos_once */
int __gthr_morphos_once (__gthread_once_t *__once, void (*__func) (void))
{
	SIG_DEF
	_D("<%s/%s():%lu> __gthread_once_t == 0x%p, __func == 0x%p\n", __FILE__, __FUNCTION__, __LINE__, __once, __func);

	if(__once == NULL || __func == NULL) {
		_D("<%s/%s():%lu> == EINVAL\n", __FILE__, __FUNCTION__, __LINE__);
		return EINVAL;
	}

	_D("<%s/%s():%lu> __once->done = %d, __once->busy = %d\n", __FILE__, __FUNCTION__, __LINE__, __once->done, __once->busy);

	if(__once->done)
		return 0;

	while(ATOMIC_STORE((LONG *) &__once->busy, 1)) {
#ifdef __ixemul
		SIG_LOCK();
		usleep(20000); /* 50 times per second */
		SIG_UNLOCK();
#else
		void (*oldhandler)(int) = signal(SIGINT, (void (*)(int)) SIG_IGN);
		usleep(20000); /* 50 times per second */
		signal(SIGINT, oldhandler);
#endif
	}

	if(!__once->done) {
		_D("<%s/%s():%lu> -> __func()\n", __FILE__, __FUNCTION__, __LINE__);
		(*__func) ();
		_D("<%s/%s():%lu> __once->done -> TRUE\n", __FILE__, __FUNCTION__, __LINE__);
		__once->done = 1;
	}
	(void)ATOMIC_STORE((LONG *) &__once->busy, 0);

	_D("<%s/%s():%lu> == 0\n", __FILE__, __FUNCTION__, __LINE__);
	return 0;
}

/* __gthr_morphos_once_unlock */
void __gthr_morphos_once_unlock (__gthread_once_t *__once)
{
	(void)ATOMIC_STORE((LONG *) &__once->busy, 0);
}

/* __gthr_morphos_key_create */
int __gthr_morphos_key_create (__gthread_key_t *__key, void (*__func) (void *))
{
	ULONG index;
	SIG_DEF

	_D("<%s/%s():%lu> __gthread_key_t == 0x%p, __func == 0x%p\n", __FILE__, __FUNCTION__, __LINE__, __key, __func);

	if(__key == NULL) {
		_D("<%s/%s():%lu> == EINVAL\n", __FILE__, __FUNCTION__, __LINE__);
		return EINVAL;
	}

	if(!LIB_MINVER((struct Library *) EXEC_BASE_NAME, 51, 46)) {
		/* If executed on old system, just fail. */
		return ENOTSUP;
	}
	SIG_LOCK();
	index = TLSAlloc(__func ? TLSTAG_DESTRUCTOR : TAG_IGNORE, (IPTR) __func, TAG_DONE);
	SIG_UNLOCK();
	if (index == TLS_INVALID_INDEX)
		return ENOMEM;
	*__key = (__gthread_key_t) index;
	return 0;
}

/* __gthr_morphos_key_delete */
int __gthr_morphos_key_delete (__gthread_key_t __key)
{
	LONG rc;
	SIG_DEF

	_D("<%s/%s():%lu> __gthread_key_t == 0x%p\n", __FILE__, __FUNCTION__, __LINE__, __key);

	SIG_LOCK();
	rc = TLSFree((ULONG) __key);
	SIG_UNLOCK();
	return rc ? 0 : EINVAL;
}

/* __gthr_morphos_getspecific */
void *__gthr_morphos_getspecific (__gthread_key_t __key)
{
	_D("<%s/%s():%lu> __gthread_key_t == 0x%p\n", __FILE__, __FUNCTION__, __LINE__, __key);

	return (void *) TLSGetValue((ULONG) __key);
}

/* __gthr_morphos_setspecific */
int __gthr_morphos_setspecific (__gthread_key_t __key, const void *__v)
{
	LONG rc;
	SIG_DEF

	_D("<%s/%s():%lu> __gthread_key_t == 0x%p, __v == 0x%p\n", __FILE__, __FUNCTION__, __LINE__, __key, __v);

	SIG_LOCK();
	rc = TLSSetValue((ULONG) __key, (APTR) __v);
	SIG_UNLOCK();
	return rc ? 0 : ENOMEM;
}

/* __gthr_morphos_mutex_init_function */
void __gthr_morphos_mutex_init_function (__gthread_mutex_t *_gthr_mutex)
{
	__internal_mutex_t *__mutex = (__internal_mutex_t *) _gthr_mutex;
	SIG_DEF

	_D("<%s/%s():%lu> __gthread_mutex_t == 0x%p\n", __FILE__, __FUNCTION__, __LINE__, __mutex);

	if(__mutex == NULL) {
		return;
	}

	SIG_LOCK();
	InitSemaphore(&__mutex->u.__sem);
	SIG_UNLOCK();

	__mutex->incond = 0;
}

/* __gthr_morphos_mutex_destroy */
int __gthr_morphos_mutex_destroy (__gthread_mutex_t *_gthr_mutex)
{
	__internal_mutex_t *__mutex = (__internal_mutex_t *) _gthr_mutex;
	SIG_DEF

	_D("<%s/%s():%lu> __gthread_mutex_t == 0x%p\n", __FILE__, __FUNCTION__, __LINE__, __mutex);

	if(__mutex == NULL) {
		_D("<%s/%s():%lu> == EINVAL\n", __FILE__, __FUNCTION__, __LINE__);
		return EINVAL;
	}

	if(SemaphoreIsInvalid(&__mutex->u.__sem)) {
		/* static mutex not yet initialized, so do nothing */
		return 0;
	}

	SIG_LOCK();

	if(!AttemptSemaphore(&__mutex->u.__sem)) {
		_D("<%s/%s():%lu> == EBUSY\n", __FILE__, __FUNCTION__, __LINE__);

		SIG_UNLOCK();
		return EBUSY;
	}

	if(__mutex->incond) {
		_D("<%s/%s():%lu> == EBUSY\n", __FILE__, __FUNCTION__, __LINE__);
		ReleaseSemaphore(&__mutex->u.__sem);

		SIG_UNLOCK();
		return EBUSY;
	}

	memset(&__mutex->u.__sem, 0, sizeof(__mutex->u.__sem));
	__gthr_morphos_mutex_init_function(_gthr_mutex);

	_D("<%s/%s():%lu> == 0\n", __FILE__, __FUNCTION__, __LINE__);

	SIG_UNLOCK();
	return 0;
}

static int __gthr_morphos_mutex_lock_generic (__gthread_mutex_t *_gthr_mutex, int recursive)
{
	__internal_mutex_t *__mutex = (__internal_mutex_t *) _gthr_mutex;
	SIG_DEF

	_D("<%s/%s():%lu> __gthread_mutex_t == 0x%p\n", __FILE__, __FUNCTION__, __LINE__, __mutex);

	if(__mutex == NULL) {
		_D("<%s/%s():%lu> == EINVAL\n", __FILE__, __FUNCTION__, __LINE__);
		return EINVAL;

	}

	SIG_LOCK();

	/* initialize static mutex */
	Forbid();
	if(SemaphoreIsInvalid(&__mutex->u.__sem))
		__gthr_morphos_mutex_init_function(_gthr_mutex);
	Permit();

	ObtainSemaphore(&__mutex->u.__sem);

	if(!recursive && __mutex->u.__sem.ss_NestCount > 1) {
		ReleaseSemaphore(&__mutex->u.__sem);
		_D("<%s/%s():%lu> == EDEADLK\n", __FILE__, __FUNCTION__, __LINE__);
		SIG_UNLOCK();
		return EDEADLK;
	}

	_D("<%s/%s():%lu> == 0\n", __FILE__, __FUNCTION__, __LINE__);

	SIG_UNLOCK();
	return 0;
}

/* __gthr_morphos_mutex_lock */
int __gthr_morphos_mutex_lock (__gthread_mutex_t *_gthr_mutex)
{
	return __gthr_morphos_mutex_lock_generic (_gthr_mutex, 0);
}

static int __gthr_morphos_mutex_trylock_generic (__gthread_mutex_t *_gthr_mutex, int recursive)
{
	__internal_mutex_t *__mutex = (__internal_mutex_t *) _gthr_mutex;
	LONG rc;
	SIG_DEF

	_D("<%s/%s():%lu> __gthread_mutex_t == 0x%p\n", __FILE__, __FUNCTION__, __LINE__, __mutex);

	if(__mutex == NULL) {
		_D("<%s/%s():%lu> == EINVAL\n", __FILE__, __FUNCTION__, __LINE__);
		return EINVAL;
	}

	SIG_LOCK();

	/* initialize static mutex */
	Forbid();
	if(SemaphoreIsInvalid(&__mutex->u.__sem))
		__gthr_morphos_mutex_init_function(_gthr_mutex);
	Permit();

	rc = AttemptSemaphore(&__mutex->u.__sem);

	if(rc) {
		if(!recursive && __mutex->u.__sem.ss_NestCount > 1) {
			ReleaseSemaphore(&__mutex->u.__sem);
			_D("<%s/%s():%lu> == EDEADLK\n", __FILE__, __FUNCTION__, __LINE__);
			SIG_UNLOCK();
			return EDEADLK;
		}
	} else {
		_D("<%s/%s():%lu> == EBUSY\n", __FILE__, __FUNCTION__, __LINE__);
		SIG_UNLOCK();
		return EBUSY;
	}

	_D("<%s/%s():%lu> == 0\n", __FILE__, __FUNCTION__, __LINE__);
	SIG_UNLOCK();
	return 0;
}

/* __gthr_morphos_mutex_trylock */
int __gthr_morphos_mutex_trylock (__gthread_mutex_t *__mutex)
{
	return __gthr_morphos_mutex_trylock_generic (__mutex, 0);
}

/* __gthr_morphos_mutex_unlock */
int __gthr_morphos_mutex_unlock (__gthread_mutex_t *_gthr_mutex)
{
	__internal_mutex_t *__mutex = (__internal_mutex_t *) _gthr_mutex;
	SIG_DEF

	_D("<%s/%s():%lu> __gthread_mutex_t == 0x%p\n", __FILE__, __FUNCTION__, __LINE__, __mutex);

	if(__mutex == NULL) {
		_D("<%s/%s():%lu> == EINVAL\n", __FILE__, __FUNCTION__, __LINE__);
		return EINVAL;
	}

	SIG_LOCK();

	/* initialize static mutex */
	Forbid();
	if(SemaphoreIsInvalid(&__mutex->u.__sem))
		__gthr_morphos_mutex_init_function(_gthr_mutex);
	Permit();

	if(__mutex->u.__sem.ss_Owner != FindTask(NULL)) {
		_D("<%s/%s():%lu> == EPERM\n", __FILE__, __FUNCTION__, __LINE__);
		SIG_UNLOCK();
		return EPERM;
	}

	ReleaseSemaphore(&__mutex->u.__sem);

	_D("<%s/%s():%lu> == 0\n", __FILE__, __FUNCTION__, __LINE__);

	SIG_UNLOCK();
	return 0;
}


static inline void UNIXTIME_TO_AMIGATIME(const struct TimeVal *from, struct TimeVal *to)
{
	const ULONG unix_to_amiga = (8 * 365 + 2) * 24 * 60 * 60;

	if(from->tv_secs >= unix_to_amiga) {
		to->tv_secs = from->tv_secs - unix_to_amiga;
		to->tv_micro = from->tv_micro;
	} else {
		to->tv_secs = 0;
		to->tv_micro = 0;
	}
}

static int __gthr_morphos_mutex_timedlock_generic (__gthread_mutex_t *_gthr_mutex,
						   const __gthread_time_t *abs_timeout,
						   int recursive)
{
	__internal_mutex_t *__mutex = (__internal_mutex_t *) _gthr_mutex;
	struct MsgPort mp;
	struct SemaphoreMessage bidmsg;
	struct timerequest tr;
	struct Message *msg;
	SIG_DEF

	_D("<%s/%s():%lu> __gthread_mutex_t == 0x%p\n", __FILE__, __FUNCTION__, __LINE__, __mutex);

	if(__mutex == NULL) {
		_D("<%s/%s():%lu> == EINVAL\n", __FILE__, __FUNCTION__, __LINE__);
		return EINVAL;
	}

	SIG_LOCK();

	/* initialize static mutex */
	Forbid();
	if(SemaphoreIsInvalid(&__mutex->u.__sem))
		__gthr_morphos_mutex_init_function(_gthr_mutex);
	Permit();

	if(AttemptSemaphore(&__mutex->u.__sem)) {
		if(!recursive && __mutex->u.__sem.ss_NestCount > 1) {
			ReleaseSemaphore(&__mutex->u.__sem);
			SIG_UNLOCK();
			return EDEADLK;
		}
		SIG_UNLOCK();
		return 0;
	}

	if(abs_timeout->tv_sec < 0 || abs_timeout->tv_nsec < 0 || abs_timeout->tv_nsec > 999999999) {
		_D("<%s/%s():%lu> == EINVAL\n", __FILE__, __FUNCTION__, __LINE__);

		SIG_UNLOCK();
		return EINVAL;
	}

	mp.mp_Node.ln_Type = NT_MSGPORT;
	mp.mp_Flags = PA_SIGNAL;
	mp.mp_SigBit = AllocSignal(-1);
	if((BYTE)mp.mp_SigBit == -1) {
		mp.mp_SigBit = SIGBREAKB_CTRL_F;
		SetSignal(1UL << mp.mp_SigBit, 0);
	}
	mp.mp_SigTask = FindTask(NULL);
	newlist((struct MinList *) &mp.mp_MsgList);

	tr.tr_node.io_Message.mn_Node.ln_Type = NT_REPLYMSG;
	tr.tr_node.io_Message.mn_ReplyPort = &mp;
	tr.tr_node.io_Message.mn_Length = sizeof(tr);

	if(OpenDevice(TIMERNAME, UNIT_WAITUTC, (APTR) &tr, 0) != 0) {
		if(mp.mp_SigBit != SIGBREAKB_CTRL_F)
			FreeSignal(mp.mp_SigBit);

		SIG_UNLOCK();
		return ENOTSUP;
	}

	bidmsg.ssm_Message.mn_Node.ln_Type = NT_MESSAGE;
	bidmsg.ssm_Message.mn_Node.ln_Name = (APTR) 0; /* exclusive lock */
	bidmsg.ssm_Message.mn_ReplyPort = &mp;
	bidmsg.ssm_Message.mn_Length = sizeof(bidmsg);
	Procure(&__mutex->u.__sem, &bidmsg);

	tr.tr_node.io_Command = TR_ADDREQUEST;
	tr.tr_time.tv_secs  = abs_timeout->tv_sec;
	tr.tr_time.tv_micro = abs_timeout->tv_nsec / 1000;
	UNIXTIME_TO_AMIGATIME(&tr.tr_time, &tr.tr_time);
	SendIO((APTR) &tr);

	msg = WaitPort(&mp);

	if(!CheckIO((APTR) &tr)) {
		AbortIO((APTR) &tr);
		WaitIO((APTR) &tr);
	}

	CloseDevice((APTR) &tr);

	if(msg == &tr.tr_node.io_Message)
		Vacate(&__mutex->u.__sem, &bidmsg);

	if((BYTE)mp.mp_SigBit != SIGBREAKB_CTRL_F)
		FreeSignal(mp.mp_SigBit);

	SIG_UNLOCK();

	return msg == &tr.tr_node.io_Message ? ETIMEDOUT : 0;
}

/* __gthr_morphos_mutex_timedlock */
int __gthr_morphos_mutex_timedlock (__gthread_mutex_t *__mutex,
				    const __gthread_time_t *__abs_timeout)
{
	return __gthr_morphos_mutex_timedlock_generic (__mutex, __abs_timeout, 0);
}

/* __gthr_morphos_recursive_mutex_init_function */
void __gthr_morphos_recursive_mutex_init_function (__gthread_recursive_mutex_t *__mutex)
{
	__gthr_morphos_mutex_init_function (__mutex);
}

/* __gthr_morphos_recursive_mutex_lock */
int __gthr_morphos_recursive_mutex_lock (__gthread_recursive_mutex_t *__mutex)
{
	return __gthr_morphos_mutex_lock_generic (__mutex, 1);
}

/* __gthr_morphos_recursive_mutex_trylock */
int __gthr_morphos_recursive_mutex_trylock (__gthread_recursive_mutex_t *__mutex)
{
	return __gthr_morphos_mutex_trylock_generic (__mutex, 1);
}

/* __gthr_morphos_recursive_mutex_unlock */
int __gthr_morphos_recursive_mutex_unlock (__gthread_recursive_mutex_t *__mutex)
{
	return __gthr_morphos_mutex_unlock (__mutex);
}

/* __gthr_morphos_recursive_mutex_timedlock */
int __gthr_morphos_recursive_mutex_timedlock (__gthread_recursive_mutex_t *__mutex,
					      const __gthread_time_t *__abs_time)
{
	return __gthr_morphos_mutex_timedlock_generic (__mutex, __abs_time, 1);
}

/* Thread */

#ifndef __ixemul
extern void __tls_call_destructors(int call_local);
#endif

static void entryfunc(struct taskmsg *msg)
{
	struct Process *self = (struct Process *) FindTask(NULL);
#ifdef __ixemul
	struct MsgPort fakemp;
	struct WBStartup wbmsg;
	struct Library *ixbase;
	struct user *mu;
#endif
	addtail((struct MinList *) &self->pr_Task.tc_MemEntry, (struct MinNode *) &msg->ml->ml_Node);

#ifdef __ixemul
	/* pr_CLI is NULL since we are a process, so ix_open will expect a wb message. Fake one. */
	fakemp.mp_Node.ln_Type = NT_MSGPORT;
	fakemp.mp_Flags = PA_IGNORE;
	newlist((struct MinList *) &fakemp.mp_MsgList);
	wbmsg.sm_Message.mn_Node.ln_Type = NT_MESSAGE;
	wbmsg.sm_Message.mn_ReplyPort = &fakemp;
	wbmsg.sm_Message.mn_Length = sizeof(wbmsg);
	wbmsg.sm_Process = &self->pr_MsgPort;
	wbmsg.sm_NumArgs = 0;
	wbmsg.sm_ToolWindow = NULL;
	wbmsg.sm_ArgList = 0;
	PutMsg(&self->pr_MsgPort, &wbmsg.sm_Message);
	ixbase = OpenLibrary("ixemul.library", 0);

#if !USE_THREAD_SAFETYNET
#warning "This code is unsafe unless if USE_THREAD_SAFETYNET is defined"
#endif
	mu = (struct user *) ix_get_long(IXID_USER, 0);
	ix_user_clone_parent(msg->parent, mu);
	ReplyMsg(&msg->syncmsg);
	sigsetmask(msg->sigmask);
#endif

	msg->func(msg->args);

#ifdef __ixemul
	sigsetmask(~0);

	ix_user_cleanup(mu);

	CloseLibrary(ixbase);
#else
	__tls_call_destructors(TRUE);
#endif

#if USE_THREAD_SAFETYNET
	Forbid();
	noderemove(&msg->node);
#endif
}

/* Must be called with signals locked and Forbid() */
static int __gthr_morphos_join_generic (struct Task *task)
{
	struct taskmsg *msg;
	struct MsgPort mp;

	msg = GetThreadInternal(task);
	if(msg == NULL) {
		/* No thread with the ID thread could be found. */
		return ESRCH;
	}

	/* Is it a detached thread? */
	if(msg->deathport.mp_SigBit == 0xff) {
		/* Thread is not a joinable thread. */
		return EINVAL;
	}

	if(msg->m.mn_ReplyPort != &msg->deathport) {
		/* Another thread is already waiting to join with this thread. */
		return EINVAL;
	}

	mp.mp_Node.ln_Type = NT_MSGPORT;
	mp.mp_Flags = PA_SIGNAL;
	mp.mp_SigBit = AllocSignal(-1);
	if((BYTE) mp.mp_SigBit == -1) {
		mp.mp_SigBit = SIGB_SINGLE;
	}
	mp.mp_SigTask = FindTask(NULL);
	newlist((struct MinList *) &mp.mp_MsgList);

	msg->m.mn_ReplyPort = &mp;

	/* WaitPort() will break Forbid() as needed */
	WaitPort(&mp);

	if(mp.mp_SigBit != SIGB_SINGLE)
		FreeSignal(mp.mp_SigBit);

	return 0;
}

#if USE_THREAD_SAFETYNET

static void __gthr_morphos_internal_create_cleanup(void)
{
	SIG_DEF

	/* Join all pending threads */
	SIG_LOCK();
	Forbid();
	for(;;) {
		struct MinNode *node;
		struct Task *task;

		node = (struct MinNode *) threadlist.mlh_Head;
		if(node->mln_Succ == NULL) {
			/* The list is empty, we're done */
			break;
		}
		task = ((struct taskmsg *) (((char *) node) - offsetof(struct taskmsg, node)))->task;

		/* Note: breaks Forbid() when needed */
		if(__gthr_morphos_join_generic(task) != 0)
			usleep(1000000 / 100); /* On error sleep 1/100th a second */
	}
	Permit();
	SIG_UNLOCK();
}

static void __gthr_morphos_internal_create_setup(void)
{
	if(atexit(__gthr_morphos_internal_create_cleanup) != 0)
		exit(EXIT_FAILURE);
}

#endif

static const struct MemList aml = {{NULL, NULL, 0, 0, NULL}, 1, {{{MEMF_CLEAR}, sizeof(struct taskmsg)}}};

int __gthr_morphos_create (__gthread_t *threadid, void *(*func) (void*),
			   void *args)
{
	struct Library *DOSBase;
	struct taskmsg *msg;
	struct MemList *ml;
	ULONG parentppcsize, parent68ksize;
	struct Process *proc;
	SIG_DEF
#ifdef __ixemul
	struct Process *self;
#endif

#if USE_THREAD_SAFETYNET
	{
		static __gthread_once_t create = __GTHREAD_ONCE_INIT;
		__gthr_morphos_once(&create, __gthr_morphos_internal_create_setup);
	}
#endif

	SIG_LOCK();

	ml = AllocEntry((struct MemList *) &aml);
	if((IPTR) ml & (1UL << 31)) {
		SIG_UNLOCK();
		return EAGAIN;
	}
	msg = ml->ml_ME[0].me_Addr;
	msg->ml = ml;
	msg->m.mn_Node.ln_Type = NT_MESSAGE;
	msg->m.mn_Node.ln_Name = msg->name; /* tested by GetThreadInternal for safety */
	msg->m.mn_ReplyPort = &msg->deathport; /* used unless if __ghread_join is used */
	msg->m.mn_Length = sizeof(*msg);
	msg->deathport.mp_Node.ln_Type = NT_MSGPORT;
	msg->deathport.mp_Flags = PA_IGNORE;
	newlist((struct MinList *) &msg->deathport.mp_MsgList);
	msg->func = func;
	msg->args = args;
#ifdef __ixemul
	msg->parent = (struct user *) ix_get_long(IXID_USER, 0);
	msg->sigmask = __omask;
	self = (struct Process *) FindTask(NULL);
	msg->syncmsg.mn_Node.ln_Type = NT_MESSAGE;
	msg->syncmsg.mn_ReplyPort = &self->pr_MsgPort;
	msg->syncmsg.mn_Length = sizeof(msg->syncmsg);
#endif

	DOSBase = OpenLibrary("dos.library", 50);
	if(DOSBase == NULL) {
		FreeEntry(ml);
		SIG_UNLOCK();
		return EAGAIN;
	}

	parentppcsize = 32768;
	NewGetTaskAttrs(NULL, &parentppcsize, sizeof(parentppcsize), TASKINFOTYPE_STACKSIZE, TAG_DONE);
	parent68ksize = 8192;
	NewGetTaskAttrs(NULL, &parent68ksize, sizeof(parent68ksize), TASKINFOTYPE_STACKSIZE_M68K, TAG_DONE);

#ifdef __ixemul
	/* if some fd's are sockets, release them so the child can obtain them */
	ix_user_release_sockets(msg->parent);
#endif

#if USE_THREAD_SAFETYNET
	Forbid();
#endif

	proc = CreateNewProcTags(NP_CodeType,     CODETYPE_PPC,
				 NP_Name,         (IPTR) "gthread",
				 NP_Entry,        (IPTR) entryfunc,
				 NP_PPC_Arg1,     (IPTR) msg,
				 NP_StartupMsg,   (IPTR) msg,
				 NP_PPCStackSize, parentppcsize,
				 NP_StackSize,    parent68ksize,
				 TAG_DONE);

	CloseLibrary(DOSBase);

	if(proc == NULL) {
#if USE_THREAD_SAFETYNET
		Permit();
#endif
		FreeEntry(ml);
		SIG_UNLOCK();
		return EAGAIN;
	}

#if USE_THREAD_SAFETYNET
	msg->task = &proc->pr_Task;
	addtail(&threadlist, &msg->node);
	Permit();
#endif

	NewGetTaskAttrs(&proc->pr_Task, threadid, sizeof(*threadid), TASKINFOTYPE_PID, TAG_DONE);

#ifdef __ixemul
	WaitPort(&self->pr_MsgPort);
	(void) GetMsg(&self->pr_MsgPort);
#endif

	SIG_UNLOCK();
	return 0;
}

int __gthr_morphos_join (__gthread_t threadid, void **value_ptr)
{
	struct Task *task;
	int rc;
	SIG_DEF

	if(value_ptr != NULL)
		return ENOTSUP;

	SIG_LOCK();
	Forbid();

	task = FindTaskByPID(threadid);
	if(task == NULL) {
		Permit();
		SIG_UNLOCK();
		return 0;
	}

	if(task == FindTask(NULL)) {
		Permit();
		/* Joining self would deadlock anyway. */
		SIG_UNLOCK();
		return EDEADLK;
	}

	rc = __gthr_morphos_join_generic(task);

	Permit();
	SIG_UNLOCK();
	return rc;
}

int __gthr_morphos_detach (__gthread_t threadid)
{
	struct Task *task;
	struct taskmsg *msg;
	SIG_DEF

	SIG_LOCK();
	Forbid();

	task = FindTaskByPID(threadid);
	if(task == NULL) {
		Permit();
		SIG_UNLOCK();
		return ESRCH;
	}

	msg = GetThreadInternal(task);
	if(msg == NULL || msg->deathport.mp_SigBit == 0xff || msg->m.mn_ReplyPort != &msg->deathport) {
		Permit();
		/* Thread is not a joinable thread. */
		SIG_UNLOCK();
		return EINVAL;
	}

	msg->deathport.mp_SigBit = 0xff;

	Permit();
	SIG_UNLOCK();
	return 0;
}

int __gthr_morphos_equal (__gthread_t t1, __gthread_t t2)
{
	return t1 == t2;
}

__gthread_t __gthr_morphos_self (void)
{
	__gthread_t threadid;
	SIG_DEF

	SIG_LOCK();
	NewGetTaskAttrs(NULL, &threadid, sizeof(threadid), TASKINFOTYPE_PID, TAG_DONE);
	SIG_UNLOCK();
	return threadid;
}

int __gthr_morphos_yield (void)
{
	SIG_DEF

	SIG_LOCK();
	Forbid();
	Permit(); /* Permit() causes a reschedule */
	SIG_UNLOCK();
	return 0;
}

/* Cond */

void __gthr_morphos_cond_init_function (__gthread_cond_t *_gthr_cond)
{
	__internal_cond_t *__cond = (__internal_cond_t *) _gthr_cond;
	SIG_DEF

	_D("<%s/%s():%lu> __gthread_cond_t == 0x%p\n", __FILE__, __FUNCTION__, __LINE__, __cond);

	if(__cond == NULL) {
		return;
	}

	SIG_LOCK();
	InitSemaphore(&__cond->u1.__sem);
	SIG_UNLOCK();
	newlist(&__cond->u2.__waiters);
}

int __gthr_morphos_cond_destroy (__gthread_cond_t *_gthr_cond)
{
	__internal_cond_t *__cond = (__internal_cond_t *) _gthr_cond;
	SIG_DEF

	_D("<%s/%s():%lu> __gthread_cond_t == 0x%p\n", __FILE__, __FUNCTION__, __LINE__, __cond);

	if(__cond == NULL) {
		_D("<%s/%s():%lu> == EINVAL\n", __FILE__, __FUNCTION__, __LINE__);
		return EINVAL;
	}

	if(SemaphoreIsInvalid(&__cond->u1.__sem)) {
		/* static cond not yet initialized, so do nothing */
		return 0;
	}

	SIG_LOCK();

	if(!AttemptSemaphore(&__cond->u1.__sem)) {
		SIG_UNLOCK();
		return EBUSY;
	}

	if(!IsListEmpty((struct List *)&__cond->u2.__waiters)) {
		ReleaseSemaphore(&__cond->u1.__sem);
		SIG_UNLOCK();
		return EBUSY;
	}

	memset(&__cond->u1.__sem, 0, sizeof(__cond->u1.__sem));
	__gthr_morphos_cond_init_function(_gthr_cond);

	_D("<%s/%s():%lu> == 0\n", __FILE__, __FUNCTION__, __LINE__);

	SIG_UNLOCK();
	return 0;
}

struct CondWaiter {
	struct MinNode node;
	struct Task *task;
	ULONG sigmask;
};

static int __gthr_morphos_cond_broadcast_generic (__gthread_cond_t *_gthr_cond, int onlyfirst)
{
	__internal_cond_t *__cond = (__internal_cond_t *) _gthr_cond;
	struct CondWaiter *waiter;
	SIG_DEF

	if(__cond == NULL) {
		return EINVAL;
	}

	SIG_LOCK();

	/* initialize static cond */
	Forbid();
	if(SemaphoreIsInvalid(&__cond->u1.__sem))
		__gthr_morphos_cond_init_function(_gthr_cond);
	Permit();

	/* signal the waiting threads */
	ObtainSemaphoreShared(&__cond->u1.__sem);

	for(waiter = (struct CondWaiter *) __cond->u2.__waiters.mlh_Head;
	    waiter->node.mln_Succ;
	    waiter = (struct CondWaiter *) waiter->node.mln_Succ) {
		Signal(waiter->task, waiter->sigmask);
		if(onlyfirst)
			break;
	}

	ReleaseSemaphore(&__cond->u1.__sem);

	SIG_UNLOCK();
	return 0;
}

int __gthr_morphos_cond_broadcast (__gthread_cond_t *_gthr_cond)
{
	return __gthr_morphos_cond_broadcast_generic (_gthr_cond, 0);
}

int __gthr_morphos_cond_timedwait (__gthread_cond_t *_gthr_cond,
				   __gthread_mutex_t *_gthr_mutex,
				   const __gthread_time_t *abs_timeout)
{
	__internal_cond_t *__cond = (__internal_cond_t *) _gthr_cond;
	__internal_mutex_t *__mutex = (__internal_mutex_t *) _gthr_mutex;
	struct CondWaiter waiter;
	BYTE signal;
	struct Task *self;
	struct MsgPort mp;
	struct timerequest tr;
	int rc = 0;
	SIG_DEF

	if(__cond == NULL || __mutex == NULL) {
		return EINVAL;
	}

	if(abs_timeout && (abs_timeout->tv_sec < 0 || abs_timeout->tv_nsec < 0 ||
			   abs_timeout->tv_nsec > 999999999)) {
		return EINVAL;
	}

	SIG_LOCK();

	Forbid();
	/* initialize static cond & mutex */
	if(SemaphoreIsInvalid(&__cond->u1.__sem))
		__gthr_morphos_cond_init_function(_gthr_cond);
	if(SemaphoreIsInvalid(&__mutex->u.__sem))
		__gthr_morphos_mutex_init_function(_gthr_mutex);
	Permit();

	signal = AllocSignal(-1);
	if(signal == -1) {
		signal = SIGBREAKB_CTRL_F;
		SetSignal(1UL << signal, 0);
	}

	self = FindTask(NULL);

	if(abs_timeout) {
		mp.mp_Node.ln_Type = NT_MSGPORT;
		mp.mp_Flags = PA_SIGNAL;
		mp.mp_SigBit = signal;
		mp.mp_SigTask = self;
		newlist((struct MinList *) &mp.mp_MsgList);

		tr.tr_node.io_Message.mn_Node.ln_Type = NT_REPLYMSG;
		tr.tr_node.io_Message.mn_ReplyPort = &mp;
		tr.tr_node.io_Message.mn_Length = sizeof(tr);

		if(OpenDevice(TIMERNAME, UNIT_WAITUTC, (APTR) &tr, 0) != 0) {
			if(signal != SIGBREAKB_CTRL_F)
				FreeSignal(signal);
			SIG_UNLOCK();
			return ENOTSUP;
		}

		tr.tr_node.io_Command = TR_ADDREQUEST;
		tr.tr_time.tv_secs  = abs_timeout->tv_sec;
		tr.tr_time.tv_micro = abs_timeout->tv_nsec / 1000;
		UNIXTIME_TO_AMIGATIME(&tr.tr_time, &tr.tr_time);
		SendIO((APTR) &tr);
	}

	/* prepare a waiter node */
	waiter.task = self;
	waiter.sigmask = 1UL << signal;

	/* add it to the end of the list */
	ObtainSemaphore(&__cond->u1.__sem);
	addtail(&__cond->u2.__waiters, &waiter.node);
	ReleaseSemaphore(&__cond->u1.__sem);

	/* wait for the condition to be signalled or the timeout */
	__mutex->incond++;
	__gthr_morphos_mutex_unlock(_gthr_mutex);

	Wait(1UL << signal);

	__gthr_morphos_mutex_lock(_gthr_mutex);
	__mutex->incond--;

	/* remove the node from the list */
	ObtainSemaphore(&__cond->u1.__sem);
	noderemove(&waiter.node);
	ReleaseSemaphore(&__cond->u1.__sem);

	if(abs_timeout) {
		if(CheckIO((APTR) &tr))
			rc = ETIMEDOUT;
		else {
			AbortIO((APTR) &tr);
			WaitIO((APTR) &tr);
		}

		CloseDevice((APTR) &tr);
	}

	if(signal != SIGBREAKB_CTRL_F)
		FreeSignal(signal);

	SIG_UNLOCK();
	return rc;
}

int __gthr_morphos_cond_wait (__gthread_cond_t *_gthr_cond, __gthread_mutex_t *_gthr_mutex)
{
	return __gthr_morphos_cond_timedwait (_gthr_cond, _gthr_mutex, NULL);
}

int __gthr_morphos_cond_wait_recursive (__gthread_cond_t *_gthr_cond,
					__gthread_recursive_mutex_t *_gthr_mutex)
{
	return __gthr_morphos_cond_timedwait (_gthr_cond, (__gthread_mutex_t *) _gthr_mutex, NULL);
}

int __gthr_morphos_cond_signal (__gthread_cond_t *_gthr_cond)
{
	return __gthr_morphos_cond_broadcast_generic (_gthr_cond, 1);
}

#ifndef HIDE_EXPORTS
#pragma GCC visibility pop
#endif

#if TESTME

#if !USE_THREAD_SAFETYNET
struct Library *SocketBase;
#include <unistd.h>
#endif

void dprintf(const char *, ...);

__gthread_once_t once = __GTHREAD_ONCE_INIT;
__gthread_mutex_t mutex = __GTHREAD_MUTEX_INIT;
__gthread_recursive_mutex_t rmutex = __GTHREAD_RECURSIVE_MUTEX_INIT;
__gthread_cond_t cond = __GTHREAD_COND_INIT;
__gthread_key_t key;

void *func(void *parm)
{
	void *value;
	int rc;

	dprintf("thread parm %p\n", parm);

	value = __gthread_getspecific(key);
	if (value != NULL)
		dprintf("unexpected key %p value %p (%s)\n", key, value, value);

	if (__gthread_setspecific(key, "lollero") != 0)
		dprintf("__gthread_setspecific failed when it shouldn't have\n");

	value = __gthread_getspecific(key);
	dprintf("key %p value %p (%s)\n", key, value, value);

	__gthread_mutex_lock(&mutex);
	sleep(2);
	__gthread_mutex_unlock(&mutex);
	if (__gthread_mutex_trylock(&mutex) == 0)
		dprintf("__gthread_mutex_trylock succeeded when it shouldn't have\n");

	dprintf("obtain the mutex %p...\n", &mutex);
	__gthread_mutex_lock(&mutex);
	dprintf("thread waiting for cond %p for up to 5 seconds...\n", &cond);
	const __gthread_time_t timeout = {time(NULL) + 5, 0};
	rc = __gthread_cond_timedwait(&cond, &mutex, &timeout);
	if (rc == 0)
		dprintf("thread got cond %p...\n", &cond);
	else if (rc == ETIMEDOUT)
		dprintf("unexpected timeout cond %p\n", &cond);
	else
		dprintf("unexpected cond %p error %d\n", &cond, rc);
	__gthread_mutex_unlock(&mutex);

	dprintf("thread done\n");
	return NULL;
}

void destructor(void *value)
{
	dprintf("destructor called with %p <%s>\n", value, value);
}

void *func2(void *ptr)
{
	int f = (int) ptr;
	dprintf("thread2 started\n");
	write(f, "2\n", 2);
	sleep(1);
	dprintf("thread2 done\n");
	write(f, "3\n", 2);
	return NULL;
}

void oncefunc(void)
{
	static int counter;
	dprintf("oncefunc called\n");
	if (counter == 1)
		dprintf("oncefunc unexpectedly called more than once\n");
	counter++;
}

int main(void)
{
	int rc;
	__gthread_t id;

	/* test __gthread_once */
	__gthread_once(&once, oncefunc);
	__gthread_once(&once, oncefunc);

	/* test recursion on recursive mutex */
	rc = __gthread_recursive_mutex_lock(&rmutex);
	if (rc != 0) {
		dprintf("failed to __gthread_recursive_mutex_lock\n");
		return 0;
	}
	rc = __gthread_recursive_mutex_lock(&rmutex);
	if (rc != 0) {
		dprintf("__gthread_recursive_mutex_lock failed when it should have succeeded\n");
		return 0;
	}
	__gthread_recursive_mutex_unlock(&rmutex);
	__gthread_recursive_mutex_unlock(&rmutex);

	/* test recursion on non-recursive mutex */
	rc = __gthread_mutex_lock(&mutex);
	if (rc != 0) {
		dprintf("failed to __gthread_mutex_lock\n");
		return 0;
	}
	rc = __gthread_mutex_lock(&mutex);
	if (rc == 0) {
		dprintf("__gthread_mutex_lock succeeded when it should have failed\n");
		return 0;
	}
	__gthread_mutex_unlock(&mutex);

	/* test key (see thread) */
	if (__gthread_key_create(&key, destructor) != 0) {
		dprintf("failed to __gthread_key_create\n");
		return 0;
	}

#if !USE_THREAD_ONLY_SETSPECIFIC
	if (__gthread_setspecific(key, "mainapp") != 0)
		dprintf("__gthread_setspecific in main app failed when it shouldn't have\n");
	dprintf("__gthread_getspecific <%s>\n", __gthread_getspecific(key));
#endif

	dprintf("main process - func %p\n", func);
	if (__gthread_create(&id, func, func) == 0) {
		const time_t t = time(NULL);
		const __gthread_time_t t1 = {t+1,0};
		usleep(100000);
		rc = __gthread_mutex_timedlock(&mutex, &t1);
		dprintf("__gthread_mutex_timedlock 1 %d\n", rc);
		if (rc != 0) {
			const __gthread_time_t t2 = {t+2,0};
			rc = __gthread_mutex_timedlock(&mutex, &t2);
			dprintf("__gthread_mutex_timedlock 2 %d\n", rc);
			if (rc != 0) {
				const __gthread_time_t t3 = {t+3,0};
				rc = __gthread_mutex_timedlock(&mutex, &t3);
				dprintf("__gthread_mutex_timedlock 3 %d\n", rc);
				if (rc == 0) {
					sleep(1);
					__gthread_mutex_unlock(&mutex);
					usleep(100000);
					dprintf("signaling cond %p\n", &cond);
					__gthread_cond_signal(&cond);
				}
				else
					dprintf("__gthread_mutex_timedlock failed when it shouldn't have\n");
			}
			else
				dprintf("__gthread_mutex_timedlock 2 unexpectedly succeeded\n");
		}
		else
			dprintf("__gthread_mutex_timedlock 1 unexpectedly succeeded\n");

		dprintf("before join threadid %d\n", id);
		rc = __gthread_join(id, NULL);
		dprintf("after join rc %d\n", rc);
	}
	else
		dprintf("__gthread_create failed unexpectedly\n");

	dprintf("launch a second thread\n");
	int f = 1; //open("/t/out", O_WRONLY|O_CREAT, 0);
	write(f, "1\n", 2);
	if (__gthread_create(&id, func2, (void *) f) == 0)
	{
		dprintf("before join threadid %d\n", id);
		write(f, "4\n", 2);
		rc = __gthread_join(id, NULL);
		dprintf("after join rc %d\n", rc);
		write(f, "5\n", 2);
	}
	else
		dprintf("__gthread_create failed unexpectedly\n");

	//close(f);

	__gthread_key_delete(key);
}
#endif
