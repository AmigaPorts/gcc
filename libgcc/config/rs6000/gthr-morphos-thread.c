/* MorphOS thread creation, joining and cleanup.  */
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

#if USE_THREAD_SAFETYNET
/* Nice hack to avoid a constructor */
static struct MinList threadlist = {
	(struct MinNode *) &threadlist.mlh_Tail, NULL, (struct MinNode *) &threadlist.mlh_Head
};
#endif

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
	struct Message *syncmsg;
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

#if !defined (__ixemul) && !defined (__newlib__)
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
	ReplyMsg(msg->syncmsg);
	sigsetmask(msg->sigmask);
#endif

	msg->func(msg->args);

#ifdef __ixemul
	sigsetmask(~0);

	ix_user_cleanup(mu);

	CloseLibrary(ixbase);
#elif defined (__newlib__)
	/* Newlib uses libstdc++'s gthread keys for thread_local objects.
	   Run the Exec key destructors before signalling thread completion.  */
	if (LIB_MINVER((struct Library *) EXEC_BASE_NAME, 51, 46))
		TLSCallDestructors(&self->pr_Task);
#else
	__tls_call_destructors(TRUE);
#endif

#if USE_THREAD_SAFETYNET
	Forbid();
	noderemove(&msg->node);
#endif
}

#if defined (__newlib__) && USE_THREAD_SAFETYNET
/* Newlib _exit calls this just before DOS Exit, which bypasses the end
   of entryfunc.  The worker owns its taskmsg and Exec frees it on exit.
   Leave task switching disabled after unlinking, as entryfunc does.  */
extern void __gthr_morphos_worker_exit (void);

void __gthr_morphos_worker_exit (void)
{
	struct Task *self = FindTask(NULL);
	struct MinNode *node;

	Forbid();
	for (node = threadlist.mlh_Head; node->mln_Succ; node = node->mln_Succ) {
		struct taskmsg *msg = (struct taskmsg *) ((char *) node
					      - offsetof(struct taskmsg, node));
		if (msg->task == self) {
			noderemove(node);
			return;
		}
	}
	Permit();
}
#endif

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
	struct Message syncmsg = { 0 };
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
	/* The child can exit before the creator consumes the reply.
	   Keep the message in the creator and use a private reply port.  */
	syncmsg.mn_ReplyPort = CreateMsgPort();
	if (syncmsg.mn_ReplyPort == NULL) {
		CloseLibrary(DOSBase);
		FreeEntry(ml);
		SIG_UNLOCK();
		return EAGAIN;
	}
	syncmsg.mn_Node.ln_Type = NT_MESSAGE;
	syncmsg.mn_Length = sizeof(syncmsg);
	msg->syncmsg = &syncmsg;

	/* if some fd's are sockets, release them so the child can obtain them */
	ix_user_release_sockets(msg->parent);
#endif

	Forbid();
	proc = CreateNewProcTags(NP_CodeType,     CODETYPE_PPC,
				 NP_Name,         (IPTR) "gthread",
				 NP_Entry,        (IPTR) entryfunc,
				 NP_PPC_Arg1,     (IPTR) msg,
				 NP_StartupMsg,   (IPTR) msg,
				 NP_PPCStackSize, parentppcsize,
				 NP_StackSize,    parent68ksize,
				 TAG_DONE);

	if (proc == NULL) {
		Permit();
		CloseLibrary(DOSBase);
#ifdef __ixemul
		DeleteMsgPort(syncmsg.mn_ReplyPort);
#endif
		FreeEntry(ml);
		SIG_UNLOCK();
		return EAGAIN;
	}

	/* Permit may let the child run to completion and free both its
	   Task and its startup message.  */
	NewGetTaskAttrs(&proc->pr_Task, threadid, sizeof(*threadid),
			TASKINFOTYPE_PID, TAG_DONE);
#if USE_THREAD_SAFETYNET
	msg->task = &proc->pr_Task;
	addtail(&threadlist, &msg->node);
#endif
	Permit();
	CloseLibrary(DOSBase);

#ifdef __ixemul
	WaitPort(syncmsg.mn_ReplyPort);
	(void) GetMsg(syncmsg.mn_ReplyPort);
	DeleteMsgPort(syncmsg.mn_ReplyPort);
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

#ifndef HIDE_EXPORTS
#pragma GCC visibility pop
#endif
