/* Thread-specific storage on MorphOS.  */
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

#ifndef HIDE_EXPORTS
#pragma GCC visibility pop
#endif
