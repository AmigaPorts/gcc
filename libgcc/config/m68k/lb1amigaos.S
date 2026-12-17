/* The 68000's 32-bit multiply and divide helpers, and the soft-float
   compares, for AmigaOS.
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

/* Faster division helpers than lb1sf68.S's, for the 68000 and 68010.
   They are built on one routine that returns both the quotient and the
   remainder, so % costs only some 30 cycles more than /, where lb1sf68.S's
   __umodsi3 divides, multiplies and subtracts: 2 to 2.6 times as slow.
   And their time doesn't grow with the divisor's width, where lb1sf68.S's
   __udivsi3 shifts a divisor of more than 16 bits right one bit at a time:
   twice as slow with a 31-bit one.  The two are 216 bytes, lb1sf68.S's four
   236, but a program that uses only / links up to 76 bytes more.

   gcc calls @__mulsi3, @__divmodsi4 and @__udivmodsi4, which take their
   arguments in d0 and d1, as SAS/C's helpers and utility.library do, and may
   clobber d0, d1, a0 and a1.  The names follow -mmangle-regparm.

   Only AmigaOS uses this file, so that other m68k targets keep upstream's
   code.  There a C library can define these helpers too, and its own must
   win: they are weak here.

   The helpers reach those in other objects with absolute jsr and jmp, not
   lb1sf68.S's PICCALL and PICJUMP: with -fbaserel and -resident those make
   a 16-bit bra, which fails to link once the linker places the two more
   than 32 KB apart.  */

#include "lb1sf68.S"

#ifdef L_amigaos_mulsi3
/* d0 = X, d1 = Y -> d0 = X * Y.  If both are less than 2^16, one multiply is
   enough.  */
	.text
	.globl	"@__mulsi3"
	.weak	"@__mulsi3"
"@__mulsi3":
	movel	d0, a0
	orl	d1, d0
	swap	d0
	tstw	d0
	jne	1f
	movel	a0, d0
	muluw	d1, d0
	rts
1:	movel	a0, d0
	movel	d2, a0
	movel	d0, d2
	muluw	d1, d2
	movel	d2, a1		| low word of X * low word of Y
	movel	d0, d2
	swap	d2
	muluw	d1, d2		| high word of X * low word of Y
	swap	d1
	muluw	d1, d0		| low word of X * high word of Y
	addw	d2, d0
	swap	d0
	clrw	d0
	addl	a1, d0
	movel	a0, d2
	rts
#endif /* L_amigaos_mulsi3 */

#ifdef L_amigaos_udivmodsi4
/* d0 = N, d1 = D -> d0 = N / D, d1 = N % D, unsigned.  Clobbers a0 and a1
   only, besides d0 and d1.  */
	.text
	.globl	"@__udivmodsi4"
	.weak	"@__udivmodsi4"
"@__udivmodsi4":
	movel	d2, a0
	movel	d1, d2
	swap	d2
	tstw	d2
	jne	3f

/* D < 2^16: divide the high word of N, then the remainder and the low
   word, or N alone if its high word is 0.  */
	movel	d0, d2
	clrw	d0
	swap	d0
	jeq	1f
	divu	d1, d0		| d0 = high remainder : high quotient
	movel	d0, a1
	movew	d2, d0		| d0 = high remainder : low word of N
	divu	d1, d0		| d0 = remainder : low quotient
	movel	d0, d1
	movel	a1, d2
	swap	d2
	movew	d0, d2		| d2 = quotient
	movel	d2, d0
	clrw	d1
	swap	d1
	movel	a0, d2
	rts
1:	divu	d1, d2		| d2 = remainder : quotient
	movew	d2, d0
	clrw	d2
	swap	d2
	movel	d2, d1
	movel	a0, d2
	rts

/* D >= 2^16, so the quotient fits in 16 bits.  Shift D left by s until
   its top bit is set.  The top 32 bits of N << s divided by the top word
   of D << s give an estimate q of the quotient, at most one too large.
   N << s - q * (D << s) comes from that divu's remainder, the low word of
   N << s and one multiply; while it is negative, q is one too large.  The
   remainder is that difference shifted back.  d2 counts c = 16 - s.  */
3:	movel	d3, sp@-
	moveq	IMM (16), d2
	cmpl	IMM (0x01000000), d1
	jcc	4f
	lsll	IMM (8), d1
	subqw	IMM (8), d2
4:	cmpl	IMM (0x10000000), d1
	jcc	5f
	lsll	IMM (4), d1
	subqw	IMM (4), d2
5:	cmpl	IMM (0x40000000), d1
	jcc	6f
	lsll	IMM (2), d1
	subqw	IMM (2), d2
6:	tstl	d1
	jmi	7f
	addl	d1, d1
	subqw	IMM (1), d2
7:	movel	d0, d3		| the low word of N << s
	swap	d3
	clrw	d3
	lsrl	d2, d3
	lsrl	d2, d0		| the top 32 bits of N << s
	swap	d1
	divu	d1, d0		| by the top word of D << s
	movew	d0, a1		| q
	movew	d3, d0
	swap	d1		| d1 = D << s
	movew	a1, d3
	mulu	d1, d3		| q times the low word of D << s
	subl	d3, d0		| N << s - q * (D << s), modulo 2^32
	jcc	9f
8:	subqw	IMM (1), a1
	addl	d1, d0
	jcc	8b
9:	negw	d2
	addw	IMM (16), d2	| s
	lsrl	d2, d0
	movel	d0, d1
	moveq	IMM (0), d0
	movew	a1, d0
	movel	sp@+, d3
	movel	a0, d2
	rts
#endif /* L_amigaos_udivmodsi4 */

#ifdef L_amigaos_divmodsi4
/* d0 = N, d1 = D -> d0 = N / D, truncated, and d1 = N % D, with N's
   sign.  */
	.text
	.globl	"@__divmodsi4"
	.weak	"@__divmodsi4"
"@__divmodsi4":
	tstl	d0
	jpl	2f
	negl	d0
	tstl	d1
	jpl	1f
	negl	d1
	jsr	"@__udivmodsi4"
	negl	d1
	rts
1:	jsr	"@__udivmodsi4"
	negl	d0
	negl	d1
	rts
2:	tstl	d1
	jmi	3f
	jmp	"@__udivmodsi4"
3:	negl	d1
	jsr	"@__udivmodsi4"
	negl	d0
	rts
#endif /* L_amigaos_divmodsi4 */

#ifdef L_muldi3
/* d0:d1 = X, a0:a1 = Y -> d0:d1 = X * Y.  At -Os, gcc also calls this for the
   64-bit product of two 32-bit numbers, so it skips a high word that is 0.
   The 68060 has no 64-bit mulu.l, and neither does -m68020-60 code.  */

/* A += B * C, modulo 2^32.  Changes T, and U on the 68000.  */
	.macro	addmul a, b, c, t, u
#ifdef __mc68020__
	movel	\b, \t
	mulul	\c, \t
#else
	movel	\b, \t
	swap	\t
	muluw	\c, \t
	movel	\c, \u
	swap	\u
	muluw	\b, \u
	addw	\u, \t
	swap	\t
	clrw	\t
	addl	\t, \a
	movel	\b, \t
	muluw	\c, \t
#endif
	addl	\t, \a
	.endm

	.text
	.globl	"_d0a0@__muldi3"
	.weak	"_d0a0@__muldi3"
"_d0a0@__muldi3":
	moveml	d2-d5, sp@-
	movel	a1, d2
	moveq	IMM (0), d5	| the sum of the cross products
	tstl	d0
	jeq	1f
	addmul	d5, d0, d2, d3, d4
1:	movel	a0, d0
	jeq	2f
	addmul	d5, d0, d1, d3, d4
/* d0:d3 = the product of the low words, d1 and d2.  */
2:	movel	d1, d3
	muluw	d2, d3
	movel	d1, d0
	swap	d0
	movel	d2, d4
	swap	d4
	muluw	d4, d0
	muluw	d1, d4
	swap	d3
	addw	d4, d3
	clrw	d4
	swap	d4
	addxl	d4, d0
	movel	d1, d4
	swap	d4
	muluw	d2, d4
	addw	d4, d3
	clrw	d4
	swap	d4
	addxl	d4, d0
	swap	d3
	addl	d5, d0
	movel	d3, d1
	moveml	sp@+, d2-d5
	rts
#endif /* L_muldi3 */

#ifdef L_amigaos_muldi3
/* With the arguments on the stack, for drand48() and the others in
   ixemul's prebuilt libc.a.  */
	.text
	FUNC (__muldi3)
	.globl	SYM (__muldi3)
	.weak	SYM (__muldi3)
SYM (__muldi3):
	moveml	sp@(4), d0/d1/a0/a1
	jmp	"_d0a0@__muldi3"
#endif /* L_amigaos_muldi3 */

/* The soft-float compares.  They compare the operands as integers; the ones
   in lb1sf68.S call __cmpdf2_internal, which links the soft-float arithmetic
   too.  IEEE numbers have the order of sign-magnitude integers, except that
   +0 and -0 are equal and NaNs are unordered.

   Floats are in d0 (x) and d1 (y), doubles in d0/d1 (x) and a0/a1 (y).  The
   functions may clobber these four registers.

   __eqdf2 returns 0 if x == y, and nonzero if x != y or unordered.
   __ledf2 returns < 0 if x < y, 0 if x == y, and > 0 if x > y or unordered,
   so that < and <= are false for NaNs.  For > and >=, gcc swaps the operands.
   __unorddf2 returns nonzero if unordered.  */

#ifdef L_amigaos_eqdf2
	.text
	.globl	"_d0a0@__eqdf2"
	.weak	"_d0a0@__eqdf2"
"_d0a0@__eqdf2":
	cmpl	a0, d0
	jne	2f
	cmpl	a1, d1
	jne	2f
/* The same bits: equal, unless a NaN.  */
	addl	d0, d0		| without the sign
	cmpl	IMM (0xffe00000), d0
	jcs	1f
	jhi	3f
	tstl	d1
	jne	3f
1:	moveq	IMM (0), d0
	rts
/* Different bits: equal only if they are +0 and -0.  */
2:	exg	d1, a0
	orl	d1, d0
	addl	d0, d0
	jne	3f
	movel	a0, d0
	movel	a1, d1
	orl	d1, d0
3:	rts
#endif /* L_amigaos_eqdf2 */

#ifdef L_amigaos_ledf2
	.text
	.globl	"_d0a0@__ledf2"
	.weak	"_d0a0@__ledf2"
"_d0a0@__ledf2":
	exg	d1, a0		| d0:a0 = x, d1:a1 = y
	tstl	d0
	jmi	5f
	tstl	d1
	jmi	4f

/* Both positive: the difference of the high words has the sign of the result.
   If x has the larger one, the result is > 0 even if x is a NaN.  */
	subl	d1, d0
	jgt	3f
	jeq	1f
	cmpl	IMM (0x7ff00000), d1
	jcs	3f
	jne	9f		| y is a NaN
	cmpw	IMM (0), a1
	jne	9f		| a NaN, else an infinity
	rts
/* The same high word.  */
1:	cmpl	IMM (0x7ff00000), d1
	jcc	2f
	cmpl	a1, a0
	jeq	3f
	jhi	9f
	moveq	IMM (-1), d0
3:	rts
2:	jne	9f		| both are NaNs
	movel	a0, d0
	movel	a1, d1
	orl	d1, d0
	jne	9f		| a NaN, else the same infinity
	rts

/* x is positive and y negative: greater, unless both are zeros.  */
4:	addl	d1, d1
	orl	d1, d0
	jne	9f
	movel	a0, d0
	movel	a1, d1
	orl	d1, d0
	jne	9f
	rts

5:	tstl	d1
	jpl	7f

/* Both negative: as above, with x and y swapped.  */
	subl	d0, d1
	jgt	9f
	jeq	6f
	cmpl	IMM (0xfff00000), d0
	jcs	8f
	jne	9f		| x is a NaN
	cmpw	IMM (0), a0
	jne	9f
8:	moveq	IMM (-1), d0
	rts
6:	cmpl	IMM (0xfff00000), d0
	jcc	2b
	moveq	IMM (0), d0
	cmpl	a1, a0
	jeq	3b
	jhi	8b
9:	moveq	IMM (1), d0
	rts

/* x is negative and y positive: less, unless both are zeros or one is a
   NaN.  */
7:	addl	d0, d0		| without the sign
	cmpl	IMM (0xffe00000), d0
	jcs	1f
	jne	9b
	cmpw	IMM (0), a0
	jne	9b
1:	cmpl	IMM (0x7ff00000), d1
	jcs	1f
	jne	9b
	cmpw	IMM (0), a1
	jne	9b
1:	orl	d1, d0
	jne	8b
	movel	a0, d0
	movel	a1, d1
	orl	d1, d0
	jne	8b
	rts
#endif /* L_amigaos_ledf2 */

#ifdef L_amigaos_unorddf2
	.text
	.globl	"_d0a0@__unorddf2"
	.weak	"_d0a0@__unorddf2"
"_d0a0@__unorddf2":
	addl	d0, d0		| without the sign
	cmpl	IMM (0xffe00000), d0
	jcs	1f
	jne	3f
	tstl	d1
	jne	3f		| a NaN, else an infinity
1:	movel	a0, d0
	addl	d0, d0
	cmpl	IMM (0xffe00000), d0
	jcs	2f
	jne	3f
	movel	a1, d0
	rts
2:	moveq	IMM (0), d0
3:	rts
#endif /* L_amigaos_unorddf2 */

#ifdef L_amigaos_eqsf2
	.text
	.globl	"_d0d1@__eqsf2"
	.weak	"_d0d1@__eqsf2"
"_d0d1@__eqsf2":
	cmpl	d1, d0
	jne	2f
/* The same bits: equal, unless a NaN.  */
	addl	d0, d0		| without the sign
	cmpl	IMM (0xff000000), d0
	jhi	1f
	moveq	IMM (0), d0
1:	rts
/* Different bits: equal only if they are +0 and -0.  */
2:	orl	d1, d0
	addl	d0, d0
	rts
#endif /* L_amigaos_eqsf2 */

#ifdef L_amigaos_lesf2
/* As __ledf2.  */
	.text
	.globl	"_d0d1@__lesf2"
	.weak	"_d0d1@__lesf2"
"_d0d1@__lesf2":
	tstl	d0
	jmi	3f
	tstl	d1
	jmi	2f
/* Both positive.  */
	subl	d1, d0
	jgt	1f
	cmpl	IMM (0x7f800000), d1
	jhi	9f		| y is a NaN
1:	rts
/* x is positive and y negative.  */
2:	addl	d1, d1
	orl	d1, d0
	jne	9f
	rts
3:	tstl	d1
	jpl	4f
/* Both negative.  */
	subl	d0, d1
	jgt	9f
	cmpl	IMM (0xff800000), d0
	jhi	9f		| x is a NaN
	movel	d1, d0
	rts
/* x is negative and y positive.  */
4:	addl	d0, d0		| without the sign
	cmpl	IMM (0xff000000), d0
	jhi	9f
	cmpl	IMM (0x7f800000), d1
	jhi	9f
	orl	d1, d0
	jeq	5f
	moveq	IMM (-1), d0
5:	rts
9:	moveq	IMM (1), d0
	rts
#endif /* L_amigaos_lesf2 */

#ifdef L_amigaos_unordsf2
	.text
	.globl	"_d0d1@__unordsf2"
	.weak	"_d0d1@__unordsf2"
"_d0d1@__unordsf2":
	addl	d0, d0		| without the sign
	cmpl	IMM (0xff000000), d0
	jhi	2f
	addl	d1, d1
	cmpl	IMM (0xff000000), d1
	jhi	1f
	moveq	IMM (0), d0
	rts
1:	moveq	IMM (1), d0
2:	rts
#endif /* L_amigaos_unordsf2 */
