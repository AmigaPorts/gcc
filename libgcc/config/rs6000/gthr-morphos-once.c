/* One-time initialization on MorphOS.  */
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

#ifndef HIDE_EXPORTS
#pragma GCC visibility pop
#endif
