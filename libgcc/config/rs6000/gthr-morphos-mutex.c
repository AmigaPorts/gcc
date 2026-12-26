/* MorphOS mutexes and recursive mutexes.  */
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

#ifndef HIDE_EXPORTS
#pragma GCC visibility pop
#endif
