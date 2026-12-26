/* Timed mutex locking on MorphOS.  */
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

/* __gthr_morphos_recursive_mutex_timedlock */
int __gthr_morphos_recursive_mutex_timedlock (__gthread_recursive_mutex_t *__mutex,
					      const __gthread_time_t *__abs_time)
{
	return __gthr_morphos_mutex_timedlock_generic (__mutex, __abs_time, 1);
}

#ifndef HIDE_EXPORTS
#pragma GCC visibility pop
#endif
