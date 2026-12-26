/* Copyright (C) 2014-2019 Free Software Foundation, Inc.
   Contributed by Kai Tietz <ktietz@redhat.com>.
   Copyright (C) 2020 Harry Sintonen <sintonen@iki.fi>.

   This file is part of the GNU Atomic Library (libatomic).

   Libatomic is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 3 of the License, or
   (at your option) any later version.

   Libatomic is distributed in the hope that it will be useful, but WITHOUT ANY
   WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
   FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
   more details.

   Under Section 7 of GPL version 3, you are granted additional
   permissions described in the GCC Runtime Library Exception, version
   3.1, as published by the Free Software Foundation.

   You should have received a copy of the GNU General Public License and
   a copy of the GCC Runtime Library Exception along with this program;
   see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
   <http://www.gnu.org/licenses/>.  */

#define UWORD __shadow_UWORD
#define __IXEMUL_EXEC_MIXING_ALLOWED
#include <exec/semaphores.h>
#include <proto/exec.h>
#undef UWORD
#ifdef __ixemul__
# include <signal.h>
#endif
#include "libatomic_i.h"

/* The target page size.  Must be no larger than the runtime page size,
   lest locking fail with virtual address aliasing (i.e. a page mmaped
   at two locations).  */
#ifndef PAGE_SIZE
#define PAGE_SIZE 4096
#endif

/* The target cacheline size.  This is an optimization; the padding that
   should be applied to the locks to keep them from interfering.  */
#ifndef CACHLINE_SIZE
#define CACHLINE_SIZE 64
#endif

/* The granularity at which locks are applied.  Almost certainly the
   cachline size is the right thing to use here.  */
#ifndef WATCH_SIZE
#define WATCH_SIZE CACHLINE_SIZE
#endif

struct lock
{
  struct SignalSemaphore sema;
  char pad[sizeof (struct SignalSemaphore) < CACHLINE_SIZE
	   ? CACHLINE_SIZE - sizeof (struct SignalSemaphore)
	   : 0];
};

#define NLOCKS (PAGE_SIZE / WATCH_SIZE)

static struct lock locks[NLOCKS];

static inline uintptr_t
addr_hash(void *ptr)
{
  return ((uintptr_t)ptr / WATCH_SIZE) % NLOCKS;
}

static inline int
SemaphoreIsValid(const struct SignalSemaphore *sema)
{
  return sema->ss_Link.ln_Type == NT_SIGNALSEM;
}

void
libat_lock_1(void *ptr)
{
  #ifdef __ixemul__
  int omask = sigsetmask(~0);
  #endif
  Forbid();
  if (!SemaphoreIsValid(&locks[addr_hash(ptr)].sema))
    InitSemaphore(&locks[addr_hash(ptr)].sema);
  Permit();
  ObtainSemaphore(&locks[addr_hash(ptr)].sema);
  #ifdef __ixemul__
  sigsetmask(omask);
  #endif
}

void
libat_unlock_1(void *ptr)
{
  if (SemaphoreIsValid(&locks[addr_hash(ptr)].sema))
  {
    #ifdef __ixemul__
    int omask = sigsetmask(~0);
    #endif
    ReleaseSemaphore(&locks[addr_hash(ptr)].sema);
    #ifdef __ixemul__
    sigsetmask(omask);
    #endif
  }
}

/* Visit the covered cache lines in increasing lock index order, even
   when a range wraps around the hash table.  Count the initial offset
   for unaligned objects and cap the length before rounding it up.  */
static inline void
lock_range (void *ptr, size_t n, bool acquire)
{
  size_t h = addr_hash (ptr);
  size_t offset = (uintptr_t) ptr % WATCH_SIZE;
  size_t nlocks, wrap, i;

  if (n == 0)
    return;
  if (n >= PAGE_SIZE - offset)
    nlocks = NLOCKS;
  else
    nlocks = (n + offset + WATCH_SIZE - 1) / WATCH_SIZE;
  wrap = h + nlocks > NLOCKS ? h + nlocks - NLOCKS : 0;

#ifdef __ixemul__
  int omask = sigsetmask (~0);
#endif
  if (acquire)
    {
      Forbid ();
      for (i = 0; i < nlocks; ++i)
	{
	  struct SignalSemaphore *sem = &locks[(h + i) % NLOCKS].sema;
	  if (!SemaphoreIsValid (sem))
	    InitSemaphore (sem);
	}
      Permit ();
    }

  /* Take the wrapped prefix [0, wrap) before the part starting at h.  */
  for (i = 0; i < nlocks; ++i)
    {
      size_t index = i < wrap ? i : h + i - wrap;
      struct SignalSemaphore *sem = &locks[index].sema;
      if (acquire)
	ObtainSemaphore (sem);
      else if (SemaphoreIsValid (sem))
	ReleaseSemaphore (sem);
    }
#ifdef __ixemul__
  sigsetmask (omask);
#endif
}

void
libat_lock_n (void *ptr, size_t n)
{
  lock_range (ptr, n, true);
}

void
libat_unlock_n (void *ptr, size_t n)
{
  lock_range (ptr, n, false);
}
