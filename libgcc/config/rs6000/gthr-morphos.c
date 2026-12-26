/* The MorphOS gthread activation switch.  */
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

#ifndef __ATTR_WEAK
#define __ATTR_WEAK __attribute__ ((weak))
#endif

/* __gthr_morphos_enable */
__ATTR_WEAK long __gthr_morphos_enable = 1;

int __gthr_morphos_active_p (void)
{
	return __gthr_morphos_enable;
}

#ifndef HIDE_EXPORTS
#pragma GCC visibility pop
#endif

#if TESTME

#define USE_THREAD_ONLY_SETSPECIFIC 0 /* 1 -> Do not allow __gthread_setspecific for non-thread callers */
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
