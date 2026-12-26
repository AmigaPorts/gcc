/* MorphOS task identity and scheduling.  */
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

#ifndef HIDE_EXPORTS
#pragma GCC visibility pop
#endif
