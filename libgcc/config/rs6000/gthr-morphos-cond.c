/* MorphOS condition variables and untimed waits.  */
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

#include "gthr-morphos-int.h"

#ifndef HIDE_EXPORTS
#pragma GCC visibility push(default)
#endif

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

	/* Claim each waiter before signalling it.  Another notify_one can
	   arrive before the first waiter has resumed.  */
	ObtainSemaphore(&__cond->u1.__sem);
	while (!IsListEmpty((struct List *) &__cond->u2.__waiters)) {
		waiter = (struct CondWaiter *) __cond->u2.__waiters.mlh_Head;
		noderemove(&waiter->node);
		waiter->node.mln_Succ = NULL;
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

int __gthr_morphos_cond_wait (__gthread_cond_t *_gthr_cond, __gthread_mutex_t *_gthr_mutex)
{
	struct CondWaiter waiter;
	BYTE signal;
	SIG_DEF

	if (_gthr_cond == NULL || _gthr_mutex == NULL)
		return EINVAL;

	SIG_LOCK();
	signal = cond_prepare_wait (_gthr_cond, _gthr_mutex, &waiter);
	cond_block (_gthr_cond, _gthr_mutex, &waiter);
	if (signal != SIGBREAKB_CTRL_F)
		FreeSignal (signal);
	SIG_UNLOCK();
	return 0;
}

int __gthr_morphos_cond_wait_recursive (__gthread_cond_t *_gthr_cond,
					__gthread_recursive_mutex_t *_gthr_mutex)
{
	return __gthr_morphos_cond_wait (_gthr_cond, _gthr_mutex);
}

int __gthr_morphos_cond_signal (__gthread_cond_t *_gthr_cond)
{
	return __gthr_morphos_cond_broadcast_generic (_gthr_cond, 1);
}

#ifndef HIDE_EXPORTS
#pragma GCC visibility pop
#endif
