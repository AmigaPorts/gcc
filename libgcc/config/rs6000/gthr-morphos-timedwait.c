/* Timed condition waits on MorphOS.  */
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

int __gthr_morphos_cond_timedwait (__gthread_cond_t *_gthr_cond,
				   __gthread_mutex_t *_gthr_mutex,
				   const __gthread_time_t *abs_timeout)
{
	struct CondWaiter waiter;
	BYTE signal;
	struct MsgPort mp;
	struct timerequest tr;
	int notified, rc = 0;
	SIG_DEF

	if (abs_timeout == NULL)
		return __gthr_morphos_cond_wait (_gthr_cond, _gthr_mutex);

	if (_gthr_cond == NULL || _gthr_mutex == NULL
	    || abs_timeout->tv_sec < 0 || abs_timeout->tv_nsec < 0
	    || abs_timeout->tv_nsec > 999999999)
		return EINVAL;

	SIG_LOCK();
	signal = cond_prepare_wait (_gthr_cond, _gthr_mutex, &waiter);

	mp.mp_Node.ln_Type = NT_MSGPORT;
	mp.mp_Flags = PA_SIGNAL;
	mp.mp_SigBit = signal;
	mp.mp_SigTask = waiter.task;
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

	notified = cond_block (_gthr_cond, _gthr_mutex, &waiter);

	if (!CheckIO ((APTR) &tr))
		AbortIO ((APTR) &tr);
	else if (!notified)
		rc = ETIMEDOUT;
	WaitIO ((APTR) &tr);
	CloseDevice((APTR) &tr);

	if(signal != SIGBREAKB_CTRL_F)
		FreeSignal(signal);

	SIG_UNLOCK();
	return rc;
}

#ifndef HIDE_EXPORTS
#pragma GCC visibility pop
#endif
