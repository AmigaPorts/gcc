/* Find out whether the machine has an FPU, for the soft-float arithmetic.
   Copyright (C) 2026 Free Software Foundation, Inc.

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

#include <exec/execbase.h>

/* Not 0 if the functions in lb1amigaos-float.S can use the FPU.  Until the
   constructor has run, they calculate in software.  */
char __amigaos_has_fpu;

/* AFF_FPU40 alone isn't enough: without AFF_68881, the 68040.library that
   handles subnormal numbers for the 68040's FPU isn't loaded.  */

static void __attribute__ ((constructor))
find_fpu (void)
{
  struct ExecBase *SysBase = *(struct ExecBase **) 4;

  __amigaos_has_fpu = (SysBase->AttnFlags & AFF_68881) != 0;
}
