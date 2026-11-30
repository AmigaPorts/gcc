/* Soft-float double compares for AmigaOS.
   Copyright (C) 2026 Free Software Foundation, Inc.

This file is part of GCC.

GCC is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the
Free Software Foundation; either version 3, or (at your option) any
later version.

This file is distributed in the hope that it will be useful, but
WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
General Public License for more details.

Under Section 7 of GPL version 3, you are granted additional
permissions described in the GCC Runtime Library Exception, version
3.1, as published by the Free Software Foundation.

You should have received a copy of the GNU General Public License and
a copy of the GCC Runtime Library Exception along with this program;
see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
<http://www.gnu.org/licenses/>.  */

/* The compares on the bits, in an object of their own: lb1sf68.S's call
   __cmpdf2_internal, which links all of its double arithmetic, 2.5 KB,
   into a program that only compares, and a C library may define the
   arithmetic itself, with calls to the ROM's math libraries.  They are
   weak, as lb1sf68.S's arithmetic is, so that a C library's own win.

   IEEE doubles order like sign-magnitude integers, so negate the
   magnitude of a negative one and compare as 64-bit integers.  +0 and -0
   are equal.  An unordered compare must make ==, <, <=, > and >= false,
   so with a NaN operand __eqdf2, __nedf2, __ltdf2 and __ledf2 return 1,
   and __gtdf2 and __gedf2 return -1.  */

__asm__ (".weak ___eqdf2; ___eqdf2 = ___ledf2");
__asm__ (".weak ___nedf2; ___nedf2 = ___ledf2");
__asm__ (".weak ___ltdf2; ___ltdf2 = ___ledf2");
__asm__ (".weak ___gtdf2; ___gtdf2 = ___gedf2");

long __ledf2 (double, double) __attribute__ ((weak));
long __gedf2 (double, double) __attribute__ ((weak));

long
__ledf2 (double x, double y)
{
  union { double d; unsigned long l[2]; } ux = { x }, uy = { y };
  unsigned long ax = ux.l[0] & 0x7fffffff, ay = uy.l[0] & 0x7fffffff;
  long long kx, ky;

  if (ax > 0x7ff00000 || (ax == 0x7ff00000 && ux.l[1] != 0)
      || ay > 0x7ff00000 || (ay == 0x7ff00000 && uy.l[1] != 0))
    return 1;
  kx = (long long) ((unsigned long long) ax << 32 | ux.l[1]);
  ky = (long long) ((unsigned long long) ay << 32 | uy.l[1]);
  if (ux.l[0] & 0x80000000)
    kx = -kx;
  if (uy.l[0] & 0x80000000)
    ky = -ky;
  return kx < ky ? -1 : kx > ky;
}

/* x >= y is y <= x, with the result negated; a NaN gives -1.  */
long
__gedf2 (double x, double y)
{
  return -__ledf2 (y, x);
}
