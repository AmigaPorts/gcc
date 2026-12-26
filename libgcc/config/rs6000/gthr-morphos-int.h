/* Private definitions shared by the MorphOS gthread objects.  */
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

#ifndef GCC_GTHR_MORPHOS_INT_H
#define GCC_GTHR_MORPHOS_INT_H

#include "gthr-morphos.h"
#include <string.h>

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

struct CondWaiter {
	struct MinNode node;
	struct Task *task;
	ULONG sigmask;
};

/* Call with signals locked.  Both kinds of wait use the same signal
   and waiter protocol.  Only a timed wait needs to open timer.device.  */
static inline BYTE
cond_prepare_wait (__gthread_cond_t *_gthr_cond, __gthread_mutex_t *_gthr_mutex,
		   struct CondWaiter *waiter)
{
	__internal_cond_t *__cond = (__internal_cond_t *) _gthr_cond;
	__internal_mutex_t *__mutex = (__internal_mutex_t *) _gthr_mutex;
	BYTE signal;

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

	waiter->task = FindTask(NULL);
	waiter->sigmask = 1UL << signal;
	return signal;
}

static inline int
cond_block (__gthread_cond_t *_gthr_cond, __gthread_mutex_t *_gthr_mutex,
	    struct CondWaiter *waiter)
{
	__internal_cond_t *__cond = (__internal_cond_t *) _gthr_cond;
	__internal_mutex_t *__mutex = (__internal_mutex_t *) _gthr_mutex;
	int notified;

	/* add it to the end of the list */
	ObtainSemaphore(&__cond->u1.__sem);
	addtail(&__cond->u2.__waiters, &waiter->node);
	ReleaseSemaphore(&__cond->u1.__sem);

	/* wait for the condition to be signalled or the timeout */
	__mutex->incond++;
	__gthr_morphos_mutex_unlock(_gthr_mutex);

	Wait(waiter->sigmask);

	/* Only the notifier clears mln_Succ.  Decide who claimed this
	   waiter before the timer can expire while we relock the mutex.  */
	ObtainSemaphore(&__cond->u1.__sem);
	notified = waiter->node.mln_Succ == NULL;
	if (!notified)
		noderemove(&waiter->node);
	ReleaseSemaphore(&__cond->u1.__sem);

	__gthr_morphos_mutex_lock(_gthr_mutex);
	__mutex->incond--;
	return notified;
}

#endif /* GCC_GTHR_MORPHOS_INT_H */
