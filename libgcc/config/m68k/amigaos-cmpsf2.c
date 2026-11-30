/* Soft-float float compares for AmigaOS.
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

/* The float compares on the bits, weak, for the reasons in
   amigaos-cmpdf2.c.  IEEE floats order like sign-magnitude integers, so
   negate the magnitude of a negative one and compare as integers.  With
   a NaN operand __eqsf2, __nesf2, __ltsf2 and __lesf2 return 1, and
   __gtsf2 and __gesf2 return -1.  */

__asm__ (".weak ___eqsf2; ___eqsf2 = ___lesf2");
__asm__ (".weak ___nesf2; ___nesf2 = ___lesf2");
__asm__ (".weak ___ltsf2; ___ltsf2 = ___lesf2");
__asm__ (".weak ___gtsf2; ___gtsf2 = ___gesf2");

long __lesf2 (float, float) __attribute__ ((weak));
long __gesf2 (float, float) __attribute__ ((weak));

long
__lesf2 (float x, float y)
{
  union { float f; unsigned long l; } ux = { x }, uy = { y };
  long kx = ux.l & 0x7fffffff, ky = uy.l & 0x7fffffff;

  if (kx > 0x7f800000 || ky > 0x7f800000)
    return 1;
  if (ux.l & 0x80000000)
    kx = -kx;
  if (uy.l & 0x80000000)
    ky = -ky;
  return kx < ky ? -1 : kx > ky;
}

/* x >= y is y <= x, with the result negated; a NaN gives -1.  */
long
__gesf2 (float x, float y)
{
  return -__lesf2 (y, x);
}
