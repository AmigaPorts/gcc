/* The 68000's 32-bit multiply and divide helpers, the 64-bit ones and shifts,
   the bit counts, and the soft-float compares, for AmigaOS.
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

/* The 64-bit divides.  They all use __amigaos_udivmoddi4, which returns the
   quotient in d0/d1 and the remainder in a0/a1.  It is also _d0a0@__udivdi3,
   whose callers ignore the remainder.  It computes 16 bits of the quotient at
   a time: the 68060 has no divu.l for a 64-bit dividend.  */

#ifdef L_udivdi3
/* d0:d1 = N, a0:a1 = D -> d0:d1 = N / D, a0:a1 = N % D, unsigned.  */
	.text
	.globl	"_d0a0@__udivdi3"
	.weak	"_d0a0@__udivdi3"
	.globl	SYM (__amigaos_udivmoddi4)
	.weak	SYM (__amigaos_udivmoddi4)
"_d0a0@__udivdi3":
SYM (__amigaos_udivmoddi4):
	movel	d2, sp@-
	movel	d3, sp@-
	movel	a1, d3
	movel	a0, d2
	jne	5f
	swap	d3
	tstw	d3
	jne	3f
	swap	d3

/* D < 2^16: one divu for each word of N, from the highest that is not 0.
   d2 = remainder : quotient.  */
	movel	d0, d2
	jeq	2f
	clrw	d2
	swap	d2
	jeq	1f
	divu	d3, d2
	swap	d0
	movew	d2, d0
	swap	d0
1:	movew	d0, d2
	divu	d3, d2
	movew	d2, d0
2:	swap	d1
	movew	d1, d2
	divu	d3, d2
	movew	d2, d1
	swap	d1
	movew	d1, d2
	divu	d3, d2
	movew	d2, d1
	clrw	d2
	swap	d2
	movel	d2, a1
	movel	sp@+, d3
	movel	sp@+, d2
	rts

/* 2^16 <= D < 2^32.  Shift D and N left by s until D's top bit is set.  Then
   the remainder, R, starts as the top 32 bits of N << s, which has 80 bits,
   and each of its other three words gives a word of the quotient.  If the
   high long of N is less than D, the first one is 0.  */
3:	swap	d3
	moveml	d4-d7, sp@-
	movel	d3, d2
	jbsr	30f		| d2 = D << s, d7 = s
	movel	d2, d3
	swap	d3
	movel	d0, d6
	moveq	IMM (-1), d5	| d0:d1 = the low 64 bits of N << s
	lsll	d7, d5
	roll	d7, d1
	movel	d1, d4
	andl	d5, d1
	eorl	d1, d4
	lsll	d7, d0
	orl	d4, d0
	cmpl	a1, d6
	jcs	4f
	moveq	IMM (16), d4
	subw	d7, d4
	lsrl	d4, d6		| R, its top 32 bits
	movel	d1, a1
	movew	d0, d1
	movel	d6, d0
	jbsr	20f
	movel	a1, d1
	moveq	IMM (0), d4
	movew	d5, d4
	movel	d4, a0		| the high long of the quotient
4:	jbsr	10f
	lsrl	d7, d0
	movel	d0, a1
	movel	a0, d0
	subal	a0, a0
	moveml	sp@+, d4-d7
	movel	sp@+, d3
	movel	sp@+, d2
	rts

/* D >= 2^32, so the quotient fits in 32 bits.  Shift D left by s until its
   top bit is set.  (N / 2) / (the high long of D << s), shifted right by
   31 - s, is the quotient or one too large.  Subtract 1, and add it again if
   the remainder is not less than D.  */
5:	cmpl	d2, d0
	jcs	8f
	moveml	d4-d7, sp@-
	moveml	d0/d1/a0/a1, sp@-
	jbsr	30f
	moveq	IMM (-1), d5	| d2 = the high long of D << s
	lsll	d7, d5
	notl	d5
	roll	d7, d3
	andl	d5, d3
	orl	d3, d2
	movel	d2, d3
	swap	d3
	lsrl	IMM (1), d0
	roxrl	IMM (1), d1
	jbsr	10f
	moveq	IMM (31), d4
	subw	d7, d4
	lsrl	d4, d1
	jeq	6f
	subql	IMM (1), d1
6:	movel	d1, d7
	moveq	IMM (0), d0
	jsr	"_d0a0@__muldi3"
	moveml	sp@+, d4/d5/a0/a1
	subl	d1, d5		| d4:d5 = the remainder
	subxl	d0, d4
	movel	d5, d1
	movel	d4, d0
	movel	a1, d2
	movel	a0, d3
	subl	d2, d1
	subxl	d3, d0
	jcs	7f
	addql	IMM (1), d7
	movel	d0, d4
	movel	d1, d5
7:	movel	d4, a0
	movel	d5, a1
	moveq	IMM (0), d0
	movel	d7, d1
	moveml	sp@+, d4-d7
	movel	sp@+, d3
	movel	sp@+, d2
	rts

/* N's high long is less than D's: the quotient is 0.  */
8:	movel	d0, a0
	movel	d1, a1
	moveq	IMM (0), d0
	moveq	IMM (0), d1
	movel	sp@+, d3
	movel	sp@+, d2
	rts

/* d0:d1 = N, d2 = D, which is greater than d0 and has its top bit set, and
   d3 = D with its words swapped -> d1 = N / D, d0 = N % D.  */
10:	swap	d1
	jbsr	20f
	movew	d5, d1
	swap	d1
	jbsr	20f
	movew	d5, d1
	rts

/* One word of the quotient: d0 = R, less than D, and the low word of d1 = the
   next word of N -> the low word of d5 = (R : word) / D, d0 = the remainder.
   R / (the high word of D) is at most two too large.  The remainder is
   computed modulo 2^32; while it is negative, the quotient is too large.  */
20:	movel	d0, d4
	divu	d3, d4
	jvs	23f
	movew	d4, d5
	movew	d1, d4
	movew	d5, d6
	mulu	d2, d6
	subl	d6, d4
	jcc	22f
21:	subqw	IMM (1), d5
	addl	d2, d4
	jcc	21b
22:	movel	d4, d0
	rts
/* The high words of R and D are the same, and the estimate is 0xffff, with
   the remainder D - ((D - R) << 16) + word.  */
23:	movel	d2, d4
	movel	d2, d6
	subl	d0, d6
	swap	d6
	moveq	IMM (0), d0
	movew	d1, d0
	moveq	IMM (-1), d5
	subl	d6, d4
	jcs	24f
	addl	d4, d0
	rts
24:	addl	d0, d4
	jcc	21b
	movel	d4, d0
	rts

/* Shift d2, not 0, left until its top bit is set.  d7 = by how many bits.  */
30:
#ifdef __mc68020__
	bfffo	d2{IMM (0):IMM (32)}, d7
	lsll	d7, d2
#else
	moveq	IMM (0), d7
	cmpl	IMM (0x00010000), d2
	jcc	31f
	swap	d2
	moveq	IMM (16), d7
31:	cmpl	IMM (0x01000000), d2
	jcc	32f
	lsll	IMM (8), d2
	addqw	IMM (8), d7
32:	cmpl	IMM (0x10000000), d2
	jcc	33f
	lsll	IMM (4), d2
	addqw	IMM (4), d7
33:	cmpl	IMM (0x40000000), d2
	jcc	34f
	lsll	IMM (2), d2
	addqw	IMM (2), d7
34:	tstl	d2
	jmi	35f
	addl	d2, d2
	addqw	IMM (1), d7
35:
#endif
	rts
#endif /* L_udivdi3 */

#ifdef L_umoddi3
	.text
	.globl	"_d0a0@__umoddi3"
	.weak	"_d0a0@__umoddi3"
"_d0a0@__umoddi3":
	jsr	SYM (__amigaos_udivmoddi4)
	movel	a0, d0
	movel	a1, d1
	rts
#endif /* L_umoddi3 */

/* D = |D|, in a0:a1.  */
	.macro	abs_divisor
	cmpw	IMM (0), a0
	jpl	2f
	exg	d0, a0
	exg	d1, a1
	negl	d1
	negxl	d0
	exg	d0, a0
	exg	d1, a1
2:
	.endm

#ifdef L_divdi3
/* Truncated.  */
	.text
	.globl	"_d0a0@__divdi3"
	.weak	"_d0a0@__divdi3"
"_d0a0@__divdi3":
	movel	d2, sp@-
	movel	a0, d2
	eorl	d0, d2		| the sign of the quotient
	tstl	d0
	jpl	1f
	negl	d1
	negxl	d0
1:	abs_divisor
	jsr	SYM (__amigaos_udivmoddi4)
	tstl	d2
	jpl	3f
	negl	d1
	negxl	d0
3:	movel	sp@+, d2
	rts
#endif /* L_divdi3 */

#ifdef L_moddi3
/* With N's sign.  */
	.text
	.globl	"_d0a0@__moddi3"
	.weak	"_d0a0@__moddi3"
"_d0a0@__moddi3":
	movel	d2, sp@-
	movel	d0, d2
	jpl	1f
	negl	d1
	negxl	d0
1:	abs_divisor
	jsr	SYM (__amigaos_udivmoddi4)
	movel	a0, d0
	movel	a1, d1
	tstl	d2
	jpl	3f
	negl	d1
	negxl	d0
3:	movel	sp@+, d2
	rts
#endif /* L_moddi3 */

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

/* The 64-bit shifts, which gcc calls where it optimizes for size.  d0:d1 = X,
   a0 = the number of bits, less than 64.  */

#ifdef L_ashldi3
	.text
	.globl	"_d0a0@__ashldi3"
	.weak	"_d0a0@__ashldi3"
"_d0a0@__ashldi3":
	movel	d2, a1
	movew	a0, d2
	subw	IMM (32), d2
	jcs	1f
	movel	d1, d0		| 32 bits or more
	lsll	d2, d0
	moveq	IMM (0), d1
	movel	a1, d2
	rts
1:	movel	d3, sp@-
	movel	d1, d3
	negw	d2
	lsrl	d2, d3		| what moves to the high long; by 32, to 0, for 0 bits
	movew	a0, d2
	lsll	d2, d0
	lsll	d2, d1
	orl	d3, d0
	movel	sp@+, d3
	movel	a1, d2
	rts
#endif /* L_ashldi3 */

#ifdef L_ashrdi3
	.text
	.globl	"_d0a0@__ashrdi3"
	.weak	"_d0a0@__ashrdi3"
"_d0a0@__ashrdi3":
	movel	d2, a1
	movew	a0, d2
	subw	IMM (32), d2
	jcs	1f
	movel	d0, d1		| 32 bits or more
	asrl	d2, d1
	addl	d0, d0
	subxl	d0, d0		| the sign
	movel	a1, d2
	rts
1:	movel	d3, sp@-
	movel	d0, d3
	negw	d2
	lsll	d2, d3		| what moves to the low long; by 32, to 0, for 0 bits
	movew	a0, d2
	asrl	d2, d0
	lsrl	d2, d1
	orl	d3, d1
	movel	sp@+, d3
	movel	a1, d2
	rts
#endif /* L_ashrdi3 */

#ifdef L_lshrdi3
	.text
	.globl	"_d0a0@__lshrdi3"
	.weak	"_d0a0@__lshrdi3"
"_d0a0@__lshrdi3":
	movel	d2, a1
	movew	a0, d2
	subw	IMM (32), d2
	jcs	1f
	movel	d0, d1		| 32 bits or more
	lsrl	d2, d1
	moveq	IMM (0), d0
	movel	a1, d2
	rts
1:	movel	d3, sp@-
	movel	d0, d3
	negw	d2
	lsll	d2, d3		| what moves to the low long; by 32, to 0, for 0 bits
	movew	a0, d2
	lsrl	d2, d0
	lsrl	d2, d1
	orl	d3, d1
	movel	sp@+, d3
	movel	a1, d2
	rts
#endif /* L_lshrdi3 */

/* The bit counts.  X is in d0, or d0:d1, and the result in d0.  From the
   68020 on, gcc counts the leading and trailing zeros of 32 bits inline.  */

#ifdef L_amigaos_clzsi2
/* The number of 0 bits above the first 1: 32 for 0, and 64.  */
	.text
	.globl	"_d0@__clzdi2"
	.weak	"_d0@__clzdi2"
"_d0@__clzdi2":
	tstl	d0
	jne	Lclz
	movel	d1, d0
	jbsr	Lclz
	moveq	IMM (32), d1
	addl	d1, d0
	rts

	.globl	"@__clzsi2"
	.weak	"@__clzsi2"
"@__clzsi2":
Lclz:
#ifdef __mc68020__
	bfffo	d0{IMM (0):IMM (32)}, d0
	rts
#else
	moveq	IMM (0), d1
	cmpl	IMM (0x10000), d0
	jcc	1f
	swap	d0
	moveq	IMM (16), d1
1:	cmpl	IMM (0x1000000), d0
	jcc	2f
	lsll	IMM (8), d0
	addqw	IMM (8), d1
2:	cmpl	IMM (0x10000000), d0
	jcc	3f
	lsll	IMM (4), d0
	addqw	IMM (4), d1
3:	cmpl	IMM (0x40000000), d0
	jcc	4f
	lsll	IMM (2), d0
	addqw	IMM (2), d1
4:	tstl	d0
	jmi	5f
	addqw	IMM (1), d1
	addl	d0, d0
	jmi	5f
	addqw	IMM (1), d1	| X is 0
5:	movel	d1, d0
	rts
#endif
#endif /* L_amigaos_clzsi2 */

#ifdef L_amigaos_ctzsi2
/* The number of 0 bits below the last 1, and 1 more for ffs, which gives 0
   for 0.  They add the zeros of the 32 bits in d0 to the count in d1.  */
	.text
	.globl	"_d0@__ffsdi2"
	.weak	"_d0@__ffsdi2"
"_d0@__ffsdi2":
	tstl	d1
	jeq	1f
	movel	d1, d0
	moveq	IMM (1), d1
	jra	Lctz
1:	moveq	IMM (33), d1
	tstl	d0
	jne	Lctz
	rts

	.globl	"_d0@__ctzdi2"
	.weak	"_d0@__ctzdi2"
"_d0@__ctzdi2":
	tstl	d1
	jeq	1f
	movel	d1, d0
	moveq	IMM (0), d1
	jra	Lctz
1:	moveq	IMM (32), d1
	jra	Lctz

	.globl	"@__ffssi2"
	.weak	"@__ffssi2"
"@__ffssi2":
	moveq	IMM (1), d1
	tstl	d0
	jne	Lctz
	rts

	.globl	"@__ctzsi2"
	.weak	"@__ctzsi2"
"@__ctzsi2":
	moveq	IMM (0), d1
Lctz:
#ifdef __mc68020__
	movel	d1, a0
	movel	d0, d1
	negl	d1
	andl	d1, d0		| only the last 1: 31 - count zeros above it
	bfffo	d0{IMM (0):IMM (32)}, d0
	moveq	IMM (31), d1
	subl	d0, d1
	movel	d1, d0
	addl	a0, d0
	rts
#else
	tstw	d0
	jne	1f
	swap	d0
	addw	IMM (16), d1
1:	tstb	d0
	jne	2f
	lsrw	IMM (8), d0
	addqw	IMM (8), d1
2:	movel	d2, a0
	moveq	IMM (15), d2
	andb	d0, d2
	jne	3f
	lsrb	IMM (4), d0
	addqw	IMM (4), d1
3:	moveq	IMM (3), d2
	andb	d0, d2
	jne	4f
	lsrb	IMM (2), d0
	addqw	IMM (2), d1
4:	btst	IMM (0), d0
	jne	5f
	addqw	IMM (1), d1
5:	movel	a0, d2
	movel	d1, d0
	rts
#endif
#endif /* L_amigaos_ctzsi2 */

#ifdef L_amigaos_clrsbsi2
/* The number of bits below the sign that are equal to it: the zeros above
   the first bit that differs, without the sign.  */
	.text
	.globl	"_d0@__clrsbdi2"
	.weak	"_d0@__clrsbdi2"
"_d0@__clrsbdi2":
	tstl	d0
	jpl	1f
	notl	d0
	notl	d1
1:	jsr	"_d0@__clzdi2"
	subql	IMM (1), d0
	rts

	.globl	"@__clrsbsi2"
	.weak	"@__clrsbsi2"
"@__clrsbsi2":
	tstl	d0
	jpl	1f
	notl	d0
1:	jsr	"@__clzsi2"
	subql	IMM (1), d0
	rts
#endif /* L_amigaos_clrsbsi2 */

/* The number of 1 bits: the sums of 2, 4 and 8 bits, side by side, and then
   of the four bytes.  */

/* d0 = the number of 1 bits in each byte of d0.  Changes d1.  */
	.macro	count_bytes
	movel	d0, d1
	lsrl	IMM (1), d1
	andl	IMM (0x55555555), d1
	subl	d1, d0
	movel	d0, d1
	lsrl	IMM (2), d1
	andl	IMM (0x33333333), d0
	andl	IMM (0x33333333), d1
	addl	d1, d0
	movel	d0, d1
	lsrl	IMM (4), d1
	addl	d1, d0
	andl	IMM (0x0f0f0f0f), d0
	.endm

/* d0 = the sum of the four bytes of d0, each up to 16.  Changes d1.  */
	.macro	sum_bytes
	movel	d0, d1
	swap	d1
	addw	d1, d0
	movew	d0, d1
	lsrw	IMM (8), d1
	addw	d1, d0
	moveq	IMM (0x7f), d1
	andl	d1, d0
	.endm

#ifdef L_amigaos_popcountsi2
	.text
	.globl	"@__popcountsi2"
	.weak	"@__popcountsi2"
"@__popcountsi2":
	count_bytes
	sum_bytes
	rts
#endif /* L_amigaos_popcountsi2 */

#ifdef L_amigaos_popcountdi2
	.text
	.globl	"_d0@__popcountdi2"
	.weak	"_d0@__popcountdi2"
"_d0@__popcountdi2":
	movel	d1, a0
	count_bytes
	exg	d0, a0
	count_bytes
	addl	a0, d0
	sum_bytes
	rts
#endif /* L_amigaos_popcountdi2 */

#ifdef L_amigaos_paritysi2
/* 1 if the number of 1 bits is odd.  The exclusive or of the halves has the
   parity of the whole, down to 4 bits, which index a table of 16 bits.  */
	.text
	.globl	"_d0@__paritydi2"
	.weak	"_d0@__paritydi2"
"_d0@__paritydi2":
	eorl	d1, d0
	.globl	"@__paritysi2"
	.weak	"@__paritysi2"
"@__paritysi2":
	movel	d0, d1
	swap	d1
	eorw	d1, d0
	movew	d0, d1
	lsrw	IMM (8), d1
	eorb	d1, d0
	moveb	d0, d1
	lsrb	IMM (4), d1
	eorb	d1, d0
	andw	IMM (15), d0
	movew	IMM (0x6996), d1
	lsrw	d0, d1
	moveq	IMM (1), d0
	andl	d1, d0
	rts
#endif /* L_amigaos_paritysi2 */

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

#include "lb1amigaos-float.S"
