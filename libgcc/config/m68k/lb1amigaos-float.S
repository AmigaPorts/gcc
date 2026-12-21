/* Soft-float arithmetic and conversions for AmigaOS.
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

/* gcc calls these functions for +, -, * and / without an FPU.  A double X is
   in d0 and d1 and Y in d2 and d3, a float X in d0 and Y in d1, and the result
   is in d0 and d1, or d0.  They may clobber d0, d1, a0 and a1, and fp0.  The
   names follow -mmangle-regparm, and the functions are weak: a program can
   define its own.

   They round to nearest, ties to even, and handle subnormal numbers,
   infinities and NaNs.  A NaN result is always the same quiet NaN.

   Code for the 68000 also runs on machines with an FPU, which is much faster:
   use it there.  A double or a subnormal float may then be off by one bit, as
   in code compiled for the FPU, because it is rounded twice: by the operation
   and when it is stored.

   In software, the exponent stays in place in a word, where one unit is 16
   for a double and 128 for a float.  Adding exponent - 1 to a mantissa that
   includes its leading bit packs the result, as that bit adds 1 to the
   exponent.  A subnormal result doesn't have the bit, and gets exponent 0.
   Rounding up may carry into the exponent, up to infinity.  */

#if defined __baserel32__
#define HAS_FPU ___amigaos_has_fpu:L(a4)
#elif defined __baserel__
#define HAS_FPU ___amigaos_has_fpu:W(a4)
#else
#define HAS_FPU ___amigaos_has_fpu
#endif

	.macro	function name
	.text
	.even
	.globl	"\name"
	.weak	"\name"
"\name":
	.endm

/* The FPU instructions are in hexadecimal, as this is assembled for the 68000
   too.  OPCODE is the operation's: 0x22 = fadd, 0x28 = fsub, 0x23 = fmul,
   0x20 = fdiv, and for floats 0x27 = fsglmul and 0x24 = fsgldiv.

   They rely on the startup code, which sets FPCR to 0 after it has opened the
   system's math libraries: those change it.  */

	.macro	fpu_double opcode
	moveml	d0-d1, sp@-
	.short	0xf217, 0x5400			| fmoved sp@, fp0
	moveml	d2-d3, sp@
	.short	0xf217, 0x5400 + \opcode	| f<op>d sp@, fp0
	.short	0xf217, 0x7400			| fmoved fp0, sp@
	moveml	sp@+, d0-d1
	rts
	.endm

	.macro	fpu_float opcode
	.short	0xf200, 0x4400			| fmoves d0, fp0
	.short	0xf201, 0x4400 + \opcode	| f<op>s d1, fp0
	.short	0xf200, 0x6400			| fmoves fp0, d0
	rts
	.endm

#ifdef L_amigaos_adddf3
/* The bits of Y that are shifted out to the right go to d6.  d4 = exponent,
   a0 < 0: X is negative, a1 < 0: the signs differ.  */
	function "_d0d2@__subdf3"
	tstb	HAS_FPU
	jne	Ldsub_fpu
	moveml	d2-d7, sp@-
	bchg	IMM (31), d2
	jra	Ldadd
Ldsub_fpu:
	fpu_double 0x28
Ldadd_fpu:
	fpu_double 0x22

	function "_d0d2@__adddf3"
	tstb	HAS_FPU
	jne	Ldadd_fpu
	moveml	d2-d7, sp@-
Ldadd:	swap	d0
	swap	d2
	movew	d0, d4
	movew	d2, d5
	movew	d4, a0
	movew	d5, d7
	eorw	d4, d7
	movew	d7, a1
	movew	IMM (0x7ff0), d7
	moveq	IMM (15), d6
	andw	d6, d0
	andw	d7, d4
	jeq	Ldadd_x_subnormal
	orw	IMM (16), d0
Ldadd_x_done:
	andw	d6, d2
	andw	d7, d5
	jeq	Ldadd_y_subnormal
	orw	IMM (16), d2
Ldadd_y_done:
	swap	d0
	swap	d2
	cmpw	d7, d4
	jeq	Ldadd_special
	cmpw	d7, d5
	jeq	Ldadd_special
	moveq	IMM (0), d6
	subw	d4, d5
	jeq	Ldadd_aligned
	jcs	3f
	addw	d5, d4			| Y has the larger exponent: swap them
	exg	d0, d2
	exg	d1, d3
	movew	a0, d6
	movew	a1, d7
	eorw	d7, d6
	movew	d6, a0
	negw	d5
3:	negw	d5
	lsrw	IMM (4), d5
	cmpw	IMM (16), d5
	jcc	Ldadd_far
	moveq	IMM (-1), d7		| shift Y right by 1 to 15 bits
	lsrl	d5, d7
	rorl	d5, d3
	rorl	d5, d2
	movel	d3, d6
	andl	d7, d3
	eorl	d3, d6
	movel	d2, d5
	andl	d7, d2
	eorl	d2, d5
	orl	d5, d3
Ldadd_aligned:
	movew	a1, d7
	jmi	Ldadd_subtract
	addl	d3, d1
	addxl	d2, d0
	btst	IMM (21), d0
	jeq	Ldadd_pack
	lsrl	IMM (1), d0
	roxrl	IMM (1), d1
	roxrl	IMM (1), d6
	jcc	4f
	orw	IMM (1), d6
4:	addw	IMM (16), d4
	cmpw	IMM (0x7ff0), d4
	jeq	Ldadd_infinity
Ldadd_pack:
	subw	IMM (16), d4
	swap	d0
	addw	d4, d0
	movew	a0, d7
	andw	IMM (0x8000), d7
	orw	d7, d0
	swap	d0
	addl	d6, d6
	jcc	6f
	jne	5f
	btst	IMM (0), d1
	jeq	6f
5:	addql	IMM (1), d1
	jcc	6f
	addql	IMM (1), d0
6:	moveml	sp@+, d2-d7
	rts

Ldadd_subtract:
	negl	d6
	subxl	d3, d1
	subxl	d2, d0
	jcc	1f
	negl	d1			| only with equal exponents: d6 is 0
	negxl	d0
	movew	a0, d7
	notw	d7
	movew	d7, a0
1:	btst	IMM (20), d0
	jne	Ldadd_pack
	movel	d0, d7
	orl	d1, d7
	orl	d6, d7
	jeq	Ldadd_zero
2:	cmpw	IMM (16), d4
	jeq	Ldadd_pack
	subw	IMM (16), d4
	addl	d6, d6
	addxl	d1, d1
	addxl	d0, d0
	btst	IMM (20), d0
	jne	Ldadd_pack
/* If it takes more than one bit, the exponents differed by 1 at most, and d6
   is 0 now.  Shift by 16 bits while possible.  */
3:	cmpl	IMM (32), d0
	jcc	2b
	cmpw	IMM (17 * 16), d4
	jle	2b
	subw	IMM (16 * 16), d4
	swap	d0
	swap	d1
	movew	d1, d0
	clrw	d1
	btst	IMM (20), d0
	jeq	3b
	jra	Ldadd_pack
Ldadd_zero:
	moveq	IMM (0), d0
	moveq	IMM (0), d1
	moveml	sp@+, d2-d7
	rts

Ldadd_x_subnormal:
	moveq	IMM (16), d4
	jra	Ldadd_x_done
Ldadd_y_subnormal:
	moveq	IMM (16), d5
	jra	Ldadd_y_done

/* Shift Y right by d5 = 16 or more.  Bit 0 of d6 is set if any bit to the
   right of d6 was.  */
Ldadd_far:
	cmpw	IMM (32), d5
	jcc	1f
	movel	d3, d6			| by 16
	swap	d6
	clrw	d6
	clrw	d3
	swap	d3
	swap	d2
	movel	d2, d7
	clrw	d7
	orl	d7, d3
	andl	IMM (0xffff), d2
	subw	IMM (16), d5
	jra	3f
1:	cmpw	IMM (55), d5
	jcc	6f
	movel	d3, d6			| by 32
	movel	d2, d3
	moveq	IMM (0), d2
	subw	IMM (32), d5
	cmpw	IMM (16), d5
	jcs	3f
	subw	IMM (16), d5		| by 16 more
	tstw	d6
	sne	d7
	clrw	d6
	swap	d6
	swap	d3
	movew	d6, d2
	movel	d3, d6
	movew	d2, d6
	moveq	IMM (0), d2
	tstb	d7
	jeq	2f
	orw	IMM (1), d6
2:	moveq	IMM (0), d7
	movew	d3, d7
	movel	d7, d3
3:	moveq	IMM (-1), d7		| by the remaining 0 to 15
	lsrl	d5, d7
	rorl	d5, d6
	rorl	d5, d3
	rorl	d5, d2
	movel	d6, d5
	andl	d7, d6
	eorl	d6, d5
	jeq	4f
	orw	IMM (1), d6
4:	movel	d3, d5
	andl	d7, d3
	eorl	d3, d5
	orl	d5, d6
	movel	d2, d5
	andl	d7, d2
	eorl	d2, d5
	orl	d5, d3
	jra	Ldadd_aligned
6:	orl	d2, d3			| less than a quarter of the last bit
	sne	d6
	andl	IMM (1), d6
	moveq	IMM (0), d2
	moveq	IMM (0), d3
	jra	Ldadd_aligned

/* X or Y is an infinity or a NaN.  */
Ldadd_special:
	andl	IMM (0xfffff), d0
	orl	d1, d0
	andl	IMM (0xfffff), d2
	orl	d3, d2
	cmpw	d7, d4
	jne	1f
	tstl	d0
	jne	Ldadd_nan
	cmpw	d7, d5
	jne	Ldadd_infinity
	tstl	d2
	jne	Ldadd_nan
	movew	a1, d7
	jpl	Ldadd_infinity
Ldadd_nan:
	movel	IMM (0x7ff80000), d0
	jra	2f
1:	tstl	d2
	jne	Ldadd_nan
	movew	a0, d6			| the sign of Y
	movew	a1, d7
	eorw	d7, d6
	movew	d6, a0
Ldadd_infinity:
	movew	a0, d0
	andw	IMM (0x8000), d0
	orw	IMM (0x7ff0), d0
	swap	d0
	clrw	d0
2:	moveq	IMM (0), d1
	moveml	sp@+, d2-d7
	rts
#endif /* L_amigaos_adddf3 */

#ifdef L_amigaos_muldf3
/* X's mantissa is shifted left by 11 bits, into the words x3 to x0, and Y's
   isn't: y3 has only 5 bits.  The product's leading bit is bit 116 or 115, so
   bits 127 to 64 are the result, perhaps after a shift by 1.  mulu takes less
   time the fewer bits are set in its source operand, so y3 and x0 are sources.

   x0 * y0, x0 * y1 and x1 * y0 are left out at first.  They add less than
   3 * 2^48, which matters only if bits 63 to 48 are just below one half of the
   last bit, or at it: Ldmul_exact adds them then.

   a0 = X's low word, a1 = (exponent - 1) * 32 + sign, with the exponent for a
   leading bit at 115.  */
	function "_d0d2@__muldf3"
	tstb	HAS_FPU
	jne	Ldmul_fpu
	moveml	d2-d7, sp@-
	swap	d0
	swap	d2
	movew	d0, d4
	movew	d2, d5
	movew	d4, d7
	eorw	d5, d7
	movew	IMM (0x7ff0), d6
	andw	d6, d4
	jeq	Ldmul_special
	andw	d6, d5
	jeq	Ldmul_special
	cmpw	d6, d4
	jeq	Ldmul_special
	cmpw	d6, d5
	jeq	Ldmul_special
	movew	d4, a1
	addw	d5, a1
	lea	a1@(-0x3ff0 - 16), a1
	movel	a1, d4
/* d0 and d2 = low:high word of the mantissas' high long, d4 = exponent - 1,
   in units of 16, d7 = the sign in bit 15.  */
Ldmul_normal:
	addw	d7, d7
	addxl	d4, d4
	movel	d4, a1
	movel	d1, a0
	rorl	IMM (5), d0		| X << 11
	swap	d1
	rorl	IMM (5), d1
	eorw	d1, d0
	andw	IMM (0xf800), d0
	eorw	d1, d0
	andw	IMM (0xf800), d1
	bset	IMM (31), d0
	andw	IMM (15), d2
	orw	IMM (16), d2

/* Now d0 = x3:x2, d1 = x1:x0, d2 = y2:y3 and d3 = y1:y0.  d6:d4 is the sum
   of a column, and d7's low word is 0.  */
	moveq	IMM (0), d6
	moveq	IMM (0), d7
	movew	d3, d4
	muluw	d0, d4			| x2 * y0
	swap	d3
	swap	d1
	movew	d1, d5
	muluw	d3, d5			| x1 * y1
	addl	d5, d4
	addxw	d7, d6
	swap	d1
	swap	d2
	movew	d2, d5
	muluw	d1, d5			| x0 * y2
	addl	d5, d4
	addxw	d7, d6
	movew	d4, d7			| bits 47 to 32
	swap	d7
	movew	d6, d4
	swap	d4
	moveq	IMM (0), d6

	movew	d0, d5
	muluw	d3, d5			| x2 * y1
	addl	d5, d4
	addxw	d7, d6
	swap	d1
	movew	d2, d5
	muluw	d1, d5			| x1 * y2
	addl	d5, d4
	addxw	d7, d6
	swap	d1
	swap	d2
	movew	d1, d5
	muluw	d2, d5			| x0 * y3
	addl	d5, d4
	addxw	d7, d6
	swap	d0
	swap	d3
	movew	d3, d5
	muluw	d0, d5			| x3 * y0
	addl	d5, d4
	addxw	d7, d6
	movew	d4, d3			| bits 63 to 48 replace y0
	movew	d6, d4
	swap	d4
	moveq	IMM (0), d6

	swap	d3
	movew	d0, d5
	muluw	d3, d5			| x3 * y1
	addl	d5, d4
	addxw	d7, d6
	swap	d1
	muluw	d2, d1			| x1 * y3
	addl	d1, d4
	addxw	d7, d6
	swap	d0
	swap	d2
	movew	d0, d1
	muluw	d2, d1			| x2 * y2
	addl	d1, d4
	addxw	d7, d6

	movew	d0, d1
	swap	d0
	movew	d2, d5
	muluw	d0, d5			| x3 * y2
	swap	d2
	muluw	d2, d1			| x2 * y3
	muluw	d2, d0			| x3 * y3
	addl	d6, d0
	swap	d4			| add the first two, shifted by 16
	addw	d5, d4
	clrw	d5
	swap	d5
	addxl	d5, d0
	addw	d1, d4
	clrw	d1
	swap	d1
	addxl	d1, d0
	swap	d4
	movel	d4, d1

/* d0:d1 = bits 127 to 64, d3 = 63 to 48, d7 = 47 to 32 in its high word.
   Bit 0 of d7 says that they are shifted left by 1.  */
	swap	d3
	btst	IMM (20), d0
	jeq	1f
	lea	a1@(32), a1
	jra	2f
1:	addl	d7, d7
	addxw	d3, d3
	addxl	d1, d1
	addxl	d0, d0
	addqw	IMM (1), d7
2:	movel	a1, d4
	cmpl	IMM (0x7fe0 * 2), d4
	jcc	Ldmul_range
	movew	d3, d5			| 0x7ff9 to 0x8000?
	subw	IMM (0x7ff9), d5
	andw	IMM (0xfff8), d5
	jeq	Ldmul_halfway
	rorw	IMM (1), d4		| sign and exponent - 1
	swap	d4
	clrw	d4
	moveq	IMM (0), d5
	addw	d3, d3
	addxl	d5, d1
	addxl	d4, d0
	moveml	sp@+, d2-d7
	rts
Ldmul_fpu:
	fpu_double 0x23

/* Round with d6, the bits to the right of d0:d1.  d4 = (exponent - 1) * 32
   + sign.  */
Ldmul_halfway:
	jbsr	Ldmul_exact
	movel	a1, d4
Ldmul_round:
	rorw	IMM (1), d4
	swap	d4
	clrw	d4
	addl	d4, d0
	addl	d6, d6
	jcc	2f
	jne	1f
	btst	IMM (0), d1
	jeq	2f
1:	addql	IMM (1), d1
	jcc	2f
	addql	IMM (1), d0
2:	moveml	sp@+, d2-d7
	rts

/* The result is infinite or subnormal.  */
Ldmul_range:
	tstl	d4
	jpl	Ldmul_infinity
	jbsr	Ldmul_exact
	movel	a1, d4
	asrl	IMM (5), d4
	negl	d4			| shift right by 1 - exponent
	cmpl	IMM (60), d4
	jcs	1f
	moveq	IMM (60), d4
1:	lsrl	IMM (1), d0
	roxrl	IMM (1), d1
	roxrl	IMM (1), d6
	jcc	2f
	orw	IMM (1), d6
2:	subqw	IMM (1), d4
	jne	1b
	movel	a1, d4
	andw	IMM (1), d4
	jra	Ldmul_round

/* Add the three products that were left out, and return in d6 bits 63 to 32
   of the product.  Its bit 0 is also set if any bit to the right was.  */
Ldmul_exact:
	movel	a0, d2
	lsll	IMM (8), d2
	lsll	IMM (3), d2		| x1:x0
	movew	d2, d5
	muluw	sp@(10), d5		| x0 * y0, with y1:y0 at sp@(8)
	movew	d2, d6
	muluw	sp@(8), d6		| x0 * y1
	swap	d2
	muluw	sp@(10), d2		| x1 * y0
	moveq	IMM (0), d4
	addl	d2, d6
	addxw	d4, d4
	movew	d5, d2
	clrw	d5
	swap	d5
	addl	d5, d6
	jcc	1f
	addqw	IMM (1), d4
1:	btst	IMM (0), d7		| d4:d6:d2 = the sum, d4 and d2 words
	jeq	2f
	addw	d2, d2
	addxl	d6, d6
	addxw	d4, d4
2:	moveq	IMM (0), d5
	swap	d7
	swap	d6
	addw	d6, d7
	addxw	d4, d3
	addxl	d5, d1
	addxl	d5, d0
	clrw	d6
	orw	d2, d6
	tstl	d6
	sne	d6
	andl	IMM (1), d6
	orw	d7, d6
	swap	d6
	movew	d3, d6
	swap	d6
	rts

/* X or Y is 0, subnormal, an infinity or a NaN.  */
Ldmul_special:
	andw	d6, d5
	andw	IMM (15), d0
	andw	IMM (15), d2
	swap	d0
	swap	d2
	movew	d7, a1
	movel	d0, d7
	orl	d1, d7			| 0 if X is 0 or an infinity
	cmpw	d6, d4
	jeq	Ldmul_x_special
	cmpw	d6, d5
	jeq	Ldmul_y_special
	extl	d4
	extl	d5
	tstw	d4
	jne	2f
	tstl	d7
	jeq	Ldmul_zero
	moveq	IMM (16), d4
1:	subl	IMM (16), d4
	addl	d1, d1
	addxl	d0, d0
	btst	IMM (20), d0
	jeq	1b
2:	tstw	d5
	jne	4f
	movel	d2, d7
	orl	d3, d7
	jeq	Ldmul_zero
	moveq	IMM (16), d5
3:	subl	IMM (16), d5
	addl	d3, d3
	addxl	d2, d2
	btst	IMM (20), d2
	jeq	3b
4:	addl	d5, d4
	subl	IMM (0x3ff0 + 16), d4
	swap	d0
	swap	d2
	movew	a1, d7
	jbsr	5f
	moveml	sp@+, d2-d7
	rts
5:	moveml	d2-d7, sp@-		| Ldmul_exact reads d3 from here
	jra	Ldmul_normal
Ldmul_x_special:
	tstl	d7
	jne	Ldmul_nan
	orl	d2, d3
	cmpw	d6, d5
	jne	1f
	tstl	d3
	jne	Ldmul_nan
	jra	2f
1:	tstw	d5
	jne	2f
	tstl	d3			| infinity * 0
	jeq	Ldmul_nan
2:	movew	a1, d7
	jra	3f
Ldmul_y_special:
	orl	d2, d3
	jne	Ldmul_nan
	tstw	d4
	jne	2b
	tstl	d7			| 0 * infinity
	jne	2b
Ldmul_nan:
	movel	IMM (0x7ff80000), d0
	jra	5f
Ldmul_infinity:
	movew	a1, d7
	rorw	IMM (1), d7
3:	movew	IMM (0x7ff0), d0
	jra	4f
Ldmul_zero:
	movew	a1, d7
	moveq	IMM (0), d0
4:	andw	IMM (0x8000), d7
	orw	d7, d0
	swap	d0
	clrw	d0
5:	moveq	IMM (0), d1
	moveml	sp@+, d2-d7
	rts
#endif /* L_amigaos_muldf3 */

#ifdef L_amigaos_divdf3
/* X's mantissa is shifted left by 10 bits and Y's by 11, into the words y3 to
   y0, so the remainder R = X is less than Y, and the quotient's first bit is
   bit 63 or 62.  Each step finds 16 bits of it: R's high long divided by y3
   is the right digit or at most 2 too large.  For the last digit that's
   enough, unless it's just above one half of the result's last bit: the
   remainder is needed only then.

   a0 = the first digit, a1 = (exponent - 1) * 32 + sign.  */

/* d0:d1 = R, d2:d3 = Y, d5 = y3 -> d0:d1 = the new R.  The digit is written to
   STORE, where it is STORED then.  Clobbers d4, d6 and d7.  */
	.macro	digit store, stored
	movel	d0, d4
	divuw	d5, d4			| d4 = remainder:digit
	jvs	8f
	movew	d4, d6
	movew	d6, \store
	movew	d2, d0
	muluw	d6, d0			| y2 * digit
	movew	d6, d7
	muluw	d3, d7			| y0 * digit
	swap	d3
	muluw	d3, d6			| y1 * digit
	swap	d3
	swap	d1			| R << 16, less y3 * digit, is d4:d1
	movew	d1, d4
	clrw	d1
	swap	d7			| d0:d7 = the sum of the products
	addw	d6, d7
	swap	d7
	clrw	d6
	swap	d6
	addxl	d6, d0
	subl	d7, d1
	subxl	d0, d4
	jcc	7f
6:	subqw	IMM (1), \stored
	addl	d3, d1
	addxl	d2, d4
	jcc	6b
7:	movel	d4, d0
	.text	1			| behind the function
8:	moveq	IMM (-1), d6
	movew	d6, \store
	jbsr	Lddiv_ffff
	jcc	7b
	jra	6b
	.text	0
	.endm

	function "_d0d2@__divdf3"
	tstb	HAS_FPU
	jne	Lddiv_fpu
	moveml	d2-d7, sp@-
	swap	d0
	swap	d2
	movew	d0, d4
	movew	d2, d5
	movew	d4, d7
	eorw	d5, d7
	movew	IMM (0x7ff0), d6
	andw	d6, d4
	jeq	Lddiv_special
	andw	d6, d5
	jeq	Lddiv_special
	cmpw	d6, d4
	jeq	Lddiv_special
	cmpw	d6, d5
	jeq	Lddiv_special
	movew	d4, a1
	subw	d5, a1
	lea	a1@(0x3ff0 - 16), a1
	movel	a1, d4
/* d0 and d2 = low:high word of the mantissas' high long, d4 = exponent - 1,
   in units of 16, d7 = the sign in bit 15.  */
Lddiv_normal:
	addw	d7, d7
	addxl	d4, d4
	movel	d4, a1
	andw	IMM (15), d0
	orw	IMM (16), d0
	rorl	IMM (6), d0		| X << 10
	swap	d1
	rorl	IMM (6), d1
	eorw	d1, d0
	andw	IMM (0xfc00), d0
	eorw	d1, d0
	andw	IMM (0xfc00), d1
	rorl	IMM (5), d2		| Y << 11
	swap	d3
	rorl	IMM (5), d3
	eorw	d3, d2
	andw	IMM (0xf800), d2
	eorw	d3, d2
	andw	IMM (0xf800), d3
	bset	IMM (31), d2
	movel	d2, d5
	swap	d5
	digit	a0, a0
	digit	sp@-, sp@
	digit	sp@-, sp@

	movew	a0, d6
	jmi	1f
	lea	a1@(-32), a1		| the first bit is bit 62
1:	movel	a1, d7
	cmpl	IMM (0x7fe0 * 2), d7
	jcc	Lddiv_range
	movel	d0, d4
	divuw	d5, d4
	jvs	Lddiv_largest
2:	tstw	d6
	jpl	Lddiv_62
	movew	d4, d6			| 11 bits to the right of the last
	andw	IMM (0x7fc), d6
	cmpw	IMM (0x400), d6
	jeq	Lddiv_halfway
Lddiv_63:
	movew	d4, d1
	swap	d1
	movew	sp@+, d1
	movew	sp@+, d0
	swap	d0
	movew	a0, d0			| d0:d1 = the digits, with swapped words
	roll	IMM (5), d0
	roll	IMM (5), d1
	movel	IMM (0x1fffff), d2
	eorl	d0, d1
	andl	d2, d1
	eorl	d0, d1
	andl	d2, d0
	rorw	IMM (1), d7		| sign and exponent - 1
	swap	d7
	clrw	d7
	moveq	IMM (0), d5
	lslw	IMM (6), d4
	addxl	d5, d1
	addxl	d7, d0
	moveml	sp@+, d2-d7
	rts
Lddiv_62:
	movew	d4, d6			| 10 bits to the right of the last
	andw	IMM (0x3fc), d6
	cmpw	IMM (0x200), d6
	jeq	Lddiv_halfway
3:	movew	d4, d1
	swap	d1
	movew	sp@+, d1
	movew	sp@+, d0
	swap	d0
	movew	a0, d0
	roll	IMM (6), d0
	roll	IMM (6), d1
	movel	IMM (0x3fffff), d2
	eorl	d0, d1
	andl	d2, d1
	eorl	d0, d1
	andl	d2, d0
	rorw	IMM (1), d7
	swap	d7
	clrw	d7
	moveq	IMM (0), d5
	lslw	IMM (7), d4
	addxl	d5, d1
	addxl	d7, d0
	moveml	sp@+, d2-d7
	rts
Lddiv_largest:
	moveq	IMM (-1), d4
	jra	2b

/* Find the exact last digit.  The quotient is never just in the middle of two
   doubles, so there is no tie.  */
Lddiv_halfway:
	digit	sp@-, sp@
	movew	sp@+, d4
	movel	a1, d7
	movew	a0, d6
	jpl	3b
	jra	Lddiv_63
Lddiv_fpu:
	fpu_double 0x20

/* d4:d1 = R << 16 - 0xffff * Y = Y - ((Y - R) << 16), when y3 is also R's
   first word.  Carry is set if it is negative.  */
Lddiv_ffff:
	movel	d3, d6
	subl	d1, d6
	movel	d2, d7
	subxl	d0, d7
	swap	d7
	swap	d6
	movew	d6, d7
	clrw	d6
	movel	d3, d1
	subl	d6, d1
	movel	d2, d4
	subxl	d7, d4
	rts

/* The result is infinite or subnormal.  */
Lddiv_range:
	tstl	d7
	jmi	1f
	addql	IMM (4), sp
	jra	Lddiv_infinity
1:	digit	sp@-, sp@
	moveq	IMM (0), d6
	orl	d0, d1
	jeq	2f
	moveq	IMM (1), d6
2:	movew	sp@+, d4
	movew	sp@+, d1
	swap	d1
	movew	d4, d1
	movew	a0, d0
	swap	d0
	movew	sp@+, d0
	movel	a1, d4
	asrl	IMM (5), d4
	negl	d4			| 1 - exponent
	addl	IMM (11), d4
	tstl	d0
	jmi	3f
	subql	IMM (1), d4
3:	cmpl	IMM (70), d4
	jcs	4f
	moveq	IMM (70), d4
4:	lsrl	IMM (1), d0
	roxrl	IMM (1), d1
	roxrl	IMM (1), d6
	jcc	5f
	orw	IMM (1), d6
5:	subqw	IMM (1), d4
	jne	4b
	movel	a1, d4
	andw	IMM (1), d4
	rorw	IMM (1), d4
	swap	d4
	clrw	d4
	orl	d4, d0
	addl	d6, d6
	jcc	7f
	jne	6f
	btst	IMM (0), d1
	jeq	7f
6:	addql	IMM (1), d1
	jcc	7f
	addql	IMM (1), d0
7:	moveml	sp@+, d2-d7
	rts

/* X or Y is 0, subnormal, an infinity or a NaN.  */
Lddiv_special:
	andw	d6, d5
	andw	IMM (15), d0
	andw	IMM (15), d2
	swap	d0
	swap	d2
	movew	d7, a1
	cmpw	d6, d4
	jeq	Lddiv_x_special
	cmpw	d6, d5
	jeq	Lddiv_y_special
	extl	d4
	extl	d5
	movel	d2, d7
	orl	d3, d7
	tstw	d5
	jne	2f
	tstl	d7
	jeq	Lddiv_by_zero
	moveq	IMM (16), d5
1:	subl	IMM (16), d5
	addl	d3, d3
	addxl	d2, d2
	btst	IMM (20), d2
	jeq	1b
2:	tstw	d4
	jne	4f
	movel	d0, d7
	orl	d1, d7
	jeq	Lddiv_zero
	moveq	IMM (16), d4
3:	subl	IMM (16), d4
	addl	d1, d1
	addxl	d0, d0
	btst	IMM (20), d0
	jeq	3b
4:	subl	d5, d4
	addl	IMM (0x3ff0 - 16), d4
	swap	d0
	swap	d2
	movew	a1, d7
	jra	Lddiv_normal
Lddiv_x_special:
	orl	d1, d0
	jne	Lddiv_nan
	cmpw	d6, d5
	jeq	Lddiv_nan		| infinity / infinity, or Y is a NaN
	movew	a1, d7
	jra	1f
Lddiv_y_special:
	orl	d3, d2
	jne	Lddiv_nan
Lddiv_zero:
	movew	a1, d7
	moveq	IMM (0), d0
	jra	2f
Lddiv_by_zero:
	movew	a1, d7
	tstw	d4
	jne	1f
	orl	d1, d0
	jne	1f
Lddiv_nan:
	movel	IMM (0x7ff80000), d0
	jra	3f
Lddiv_infinity:
	movew	a1, d7
	rorw	IMM (1), d7
1:	movew	IMM (0x7ff0), d0
2:	andw	IMM (0x8000), d7
	orw	d7, d0
	swap	d0
	clrw	d0
3:	moveq	IMM (0), d1
	moveml	sp@+, d2-d7
	rts
#endif /* L_amigaos_divdf3 */

#ifdef L_amigaos_addsf3
/* As __adddf3: the bits of Y that are shifted out to the right go to d4,
   d2 = exponent, a0 < 0: X is negative, a1 < 0: the signs differ.  */
	function "_d0d1@__subsf3"
	tstb	HAS_FPU
	jne	Lfsub_fpu
	bchg	IMM (31), d1
	jra	Lfadd
Lfsub_fpu:
	fpu_float 0x28
Lfadd_fpu:
	fpu_float 0x22

	function "_d0d1@__addsf3"
	tstb	HAS_FPU
	jne	Lfadd_fpu
Lfadd:	moveml	d2-d5, sp@-
	swap	d0
	swap	d1
	movew	d0, d2
	movew	d1, d3
	movew	d2, a0
	movew	d3, d4
	eorw	d2, d4
	movew	d4, a1
	movew	IMM (0x7f80), d5
	moveq	IMM (0x7f), d4
	andw	d4, d0
	andw	d5, d2
	jeq	Lfadd_x_subnormal
	orw	IMM (0x80), d0
Lfadd_x_done:
	andw	d4, d1
	andw	d5, d3
	jeq	Lfadd_y_subnormal
	orw	IMM (0x80), d1
Lfadd_y_done:
	swap	d0
	swap	d1
	cmpw	d5, d2
	jeq	Lfadd_special
	cmpw	d5, d3
	jeq	Lfadd_special
	moveq	IMM (0), d4
	subw	d2, d3
	jeq	Lfadd_aligned
	jcs	1f
	addw	d3, d2			| Y has the larger exponent: swap them
	exg	d0, d1
	movew	a0, d4
	movew	a1, d5
	eorw	d5, d4
	movew	d4, a0
	negw	d3
1:	negw	d3
	lsrw	IMM (7), d3
	cmpw	IMM (26), d3
	jcc	Lfadd_far
	moveq	IMM (-1), d5
	lsrl	d3, d5
	rorl	d3, d1
	movel	d1, d4
	andl	d5, d1
	eorl	d1, d4
Lfadd_aligned:
	movew	a1, d5
	jmi	Lfadd_subtract
	addl	d1, d0
	btst	IMM (24), d0
	jeq	Lfadd_pack
	lsrl	IMM (1), d0
	roxrl	IMM (1), d4
	jcc	2f
	orw	IMM (1), d4
2:	addw	IMM (0x80), d2
	cmpw	IMM (0x7f80), d2
	jeq	Lfadd_infinity
Lfadd_pack:
	subw	IMM (0x80), d2
	swap	d0
	addw	d2, d0
	movew	a0, d5
	andw	IMM (0x8000), d5
	orw	d5, d0
	swap	d0
	addl	d4, d4
	jcc	4f
	jne	3f
	btst	IMM (0), d0
	jeq	4f
3:	addql	IMM (1), d0
4:	moveml	sp@+, d2-d5
	rts

Lfadd_subtract:
	negl	d4
	subxl	d1, d0
	jcc	1f
	negl	d0			| only with equal exponents: d4 is 0
	movew	a0, d5
	notw	d5
	movew	d5, a0
1:	btst	IMM (23), d0
	jne	Lfadd_pack
	movel	d0, d5
	orl	d4, d5
	jeq	Lfadd_zero
2:	cmpw	IMM (0x80), d2
	jeq	Lfadd_pack
	subw	IMM (0x80), d2
	addl	d4, d4
	addxl	d0, d0
	btst	IMM (23), d0
	jeq	2b
	jra	Lfadd_pack
Lfadd_zero:
	moveq	IMM (0), d0
	moveml	sp@+, d2-d5
	rts

Lfadd_x_subnormal:
	movew	IMM (0x80), d2
	jra	Lfadd_x_done
Lfadd_y_subnormal:
	movew	IMM (0x80), d3
	jra	Lfadd_y_done
Lfadd_far:				| less than a quarter of the last bit
	tstl	d1
	sne	d4
	andl	IMM (1), d4
	moveq	IMM (0), d1
	jra	Lfadd_aligned

/* X or Y is an infinity or a NaN.  */
Lfadd_special:
	andl	IMM (0x7fffff), d0
	andl	IMM (0x7fffff), d1
	cmpw	d5, d2
	jne	1f
	tstl	d0
	jne	Lfadd_nan
	cmpw	d5, d3
	jne	Lfadd_infinity
	tstl	d1
	jne	Lfadd_nan
	movew	a1, d5
	jpl	Lfadd_infinity
Lfadd_nan:
	movel	IMM (0x7fc00000), d0
	jra	2f
1:	tstl	d1
	jne	Lfadd_nan
	movew	a0, d4			| the sign of Y
	movew	a1, d5
	eorw	d5, d4
	movew	d4, a0
Lfadd_infinity:
	movew	a0, d0
	andw	IMM (0x8000), d0
	orw	IMM (0x7f80), d0
	swap	d0
	clrw	d0
2:	moveml	sp@+, d2-d5
	rts
#endif /* L_amigaos_addsf3 */

#ifdef L_amigaos_mulsf3
/* The product's leading bit is bit 47 or 46.  Shift it to bit 47, so the
   result is bits 47 to 24.

   a1 = (exponent - 1) * 256 + sign, with the exponent for a leading bit at
   46.  */
	function "_d0d1@__mulsf3"
	tstb	HAS_FPU
	jne	Lfmul_fpu
	moveml	d2-d5, sp@-
	swap	d0
	swap	d1
	movew	d0, d2
	movew	d1, d3
	movew	d2, d5
	eorw	d3, d5
	movew	IMM (0x7f80), d4
	andw	d4, d2
	jeq	Lfmul_special
	andw	d4, d3
	jeq	Lfmul_special
	cmpw	d4, d2
	jeq	Lfmul_special
	cmpw	d4, d3
	jeq	Lfmul_special
	movew	d2, a1
	addw	d3, a1
	lea	a1@(-0x3f80 - 0x80), a1
	movel	a1, d2
/* d0 and d1 = low:high word of the mantissas, d2 = exponent - 1, in units of
   128, d5 = the sign in bit 15.  */
Lfmul_normal:
	addw	d5, d5
	addxl	d2, d2
	movel	d2, a1
	moveq	IMM (0x7f), d4
	andw	d4, d0
	andw	d4, d1
	orw	IMM (0x80), d0
	orw	IMM (0x80), d1
	movew	d0, d5
	muluw	d1, d5			| high * high, 16 bits
	movel	d0, d3
	swap	d3
	movew	d3, d2
	muluw	d1, d3			| X low * Y high
	swap	d1
	muluw	d1, d2			| low * low
	muluw	d0, d1			| Y low * X high
	movel	d1, d0
	addl	d3, d0
	swap	d5
	addl	d5, d0
	movew	d2, d5
	clrw	d2
	swap	d2
	addl	d2, d0			| d0 = bits 47 to 16, d5 = 15 to 0
	jmi	1f
	addw	d5, d5
	addxl	d0, d0
	jra	2f
1:	lea	a1@(256), a1
2:	movel	a1, d4
	cmpl	IMM (0x7f00 * 2), d4
	jcc	Lfmul_range
Lfmul_pack:
	rorw	IMM (1), d4		| sign and exponent - 1
	swap	d4
	clrw	d4
	cmpb	IMM (0x80), d0
	jeq	Lfmul_halfway
3:	lsrl	IMM (8), d0		| X = the first bit to the right
	addxl	d4, d0
	moveml	sp@+, d2-d5
	rts
Lfmul_halfway:
	tstw	d5
	jne	3b
	btst	IMM (8), d0
	jne	3b
	clrb	d0			| a tie, and the last bit is 0
	jra	3b
Lfmul_fpu:
	fpu_float 0x27

/* The result is infinite or subnormal.  */
Lfmul_range:
	tstl	d4
	jpl	Lfmul_infinity
	asrl	IMM (8), d4
	negl	d4			| shift right by 1 - exponent
	cmpl	IMM (40), d4
	jcs	1f
	moveq	IMM (40), d4
1:	lsrl	IMM (1), d0
	roxrw	IMM (1), d5
	jcc	2f
	orw	IMM (1), d5
2:	subqw	IMM (1), d4
	jne	1b
	movel	a1, d4
	andw	IMM (1), d4
	jra	Lfmul_pack

/* X or Y is 0, subnormal, an infinity or a NaN.  */
Lfmul_special:
	andw	d4, d3
	movew	d5, a1
	andw	IMM (0x7f), d0
	andw	IMM (0x7f), d1
	swap	d0
	swap	d1
	cmpw	d4, d2
	jeq	Lfmul_x_special
	cmpw	d4, d3
	jeq	Lfmul_y_special
	extl	d2
	extl	d3
	tstw	d2
	jne	2f
	tstl	d0
	jeq	Lfmul_zero
	movew	IMM (0x80), d2
1:	subl	IMM (0x80), d2
	addl	d0, d0
	btst	IMM (23), d0
	jeq	1b
2:	tstw	d3
	jne	4f
	tstl	d1
	jeq	Lfmul_zero
	movew	IMM (0x80), d3
3:	subl	IMM (0x80), d3
	addl	d1, d1
	btst	IMM (23), d1
	jeq	3b
4:	addl	d3, d2
	subl	IMM (0x3f80 + 0x80), d2
	swap	d0
	swap	d1
	jra	Lfmul_normal
Lfmul_x_special:
	tstl	d0
	jne	Lfmul_nan
	cmpw	d4, d3
	jne	1f
	tstl	d1
	jne	Lfmul_nan
	jra	2f
1:	tstw	d3
	jne	2f
	tstl	d1			| infinity * 0
	jeq	Lfmul_nan
	jra	2f
Lfmul_y_special:
	tstl	d1
	jne	Lfmul_nan
	tstw	d2
	jne	2f
	tstl	d0			| 0 * infinity
	jne	2f
Lfmul_nan:
	movel	IMM (0x7fc00000), d0
	moveml	sp@+, d2-d5
	rts
Lfmul_infinity:
	movew	a1, d5
	rorw	IMM (1), d5
2:	movew	IMM (0x7f80), d0
	jra	3f
Lfmul_zero:
	moveq	IMM (0), d0
3:	andw	IMM (0x8000), d5
	orw	d5, d0
	swap	d0
	clrw	d0
	moveml	sp@+, d2-d5
	rts
#endif /* L_amigaos_mulsf3 */

#ifdef L_amigaos_divsf3
/* As __divdf3, with two digits: X << 7 is the first remainder R, and
   Y << 8 = y1:y0.  The quotient's first bit is bit 31 or 30.

   d3 = the first digit, a1 = (exponent - 1) * 256 + sign.  */
	function "_d0d1@__divsf3"
	tstb	HAS_FPU
	jne	Lfdiv_fpu
	moveml	d2-d5, sp@-
	swap	d0
	swap	d1
	movew	d0, d2
	movew	d1, d3
	movew	d2, d5
	eorw	d3, d5
	movew	IMM (0x7f80), d4
	andw	d4, d2
	jeq	Lfdiv_special
	andw	d4, d3
	jeq	Lfdiv_special
	cmpw	d4, d2
	jeq	Lfdiv_special
	cmpw	d4, d3
	jeq	Lfdiv_special
	movew	d2, a1
	subw	d3, a1
	lea	a1@(0x3f80 - 0x80), a1
	movel	a1, d2
/* d0 and d1 = low:high word of the mantissas, d2 = exponent - 1, in units of
   128, d5 = the sign in bit 15.  */
Lfdiv_normal:
	addw	d5, d5
	addxl	d2, d2
	movel	d2, a1
	andw	IMM (0x7f), d0
	orw	IMM (0x80), d0
	swap	d0
	lsll	IMM (7), d0
	swap	d1
	lsll	IMM (8), d1
	bset	IMM (31), d1
	movel	d1, d5
	swap	d5			| y1
	divuw	d5, d0			| no overflow, as R < 2^31
	movew	d0, d3
	clrw	d0
	movew	d3, d4
	muluw	d1, d4
	subl	d4, d0
	jcc	2f
1:	subqw	IMM (1), d3
	addl	d1, d0
	jcc	1b
2:	tstw	d3
	jmi	3f
	lea	a1@(-256), a1
3:	movel	a1, d2
	cmpl	IMM (0x7f00 * 2), d2
	jcc	Lfdiv_range
	movel	d0, d4
	divuw	d5, d4
	jvs	Lfdiv_largest
4:	tstw	d3
	jpl	Lfdiv_30
	movew	d4, d5			| 8 bits to the right of the last
	andw	IMM (0xfc), d5
	cmpw	IMM (0x80), d5
	jeq	Lfdiv_halfway
Lfdiv_31:
	rorw	IMM (1), d2		| sign and exponent - 1
	swap	d2
	clrw	d2
	swap	d3
	movew	d4, d3
	lsrl	IMM (8), d3		| X = the first bit to the right
	addxl	d2, d3
	movel	d3, d0
	moveml	sp@+, d2-d5
	rts
Lfdiv_30:
	movew	d4, d5			| 7 bits to the right of the last
	andw	IMM (0x7c), d5
	cmpw	IMM (0x40), d5
	jeq	Lfdiv_halfway
5:	rorw	IMM (1), d2
	swap	d2
	clrw	d2
	swap	d3
	movew	d4, d3
	lsrl	IMM (7), d3
	addxl	d2, d3
	movel	d3, d0
	moveml	sp@+, d2-d5
	rts
Lfdiv_largest:
	moveq	IMM (-1), d4
	jra	4b
Lfdiv_halfway:
	jbsr	Lfdiv_exact
	tstw	d3
	jpl	5b
	jra	Lfdiv_31
Lfdiv_fpu:
	fpu_float 0x24

/* Return the exact last digit in d4, and the new remainder in d0.  */
Lfdiv_exact:
	movel	d1, d5
	swap	d5
	movel	d0, d4
	divuw	d5, d4
	jvs	2f
	movew	d4, d5
	clrw	d4
	movew	d5, d0
	muluw	d1, d0
	subl	d0, d4
	jcc	3f
1:	subqw	IMM (1), d5
	addl	d1, d4
	jcc	1b
	jra	3f
2:	moveq	IMM (-1), d5		| R << 16 - 0xffff * Y
	negl	d0
	addl	d1, d0
	swap	d0
	clrw	d0
	movel	d1, d4
	subl	d0, d4
	jcs	1b
3:	movel	d4, d0
	movew	d5, d4
	rts

/* The result is infinite or subnormal.  */
Lfdiv_range:
	tstl	d2
	jpl	Lfdiv_infinity
	jbsr	Lfdiv_exact
	asrl	IMM (8), d2
	negl	d2			| 1 - exponent
	swap	d3
	movew	d4, d3
	tstl	d0
	sne	d5			| the remainder
	tstl	d3
	jmi	1f
	subql	IMM (1), d2
	jeq	4f
1:	cmpl	IMM (40), d2
	jcs	2f
	moveq	IMM (40), d2
2:	lsrl	IMM (1), d3
	jcc	3f
	st	d5
3:	subqw	IMM (1), d2
	jne	2b
4:	movel	a1, d2
	andw	IMM (1), d2
	rorw	IMM (1), d2
	swap	d2
	clrw	d2
	cmpb	IMM (0x80), d3
	jne	5f
	tstb	d5
	jne	5f
	btst	IMM (8), d3
	jne	5f
	clrb	d3			| a tie, and the last bit is 0
5:	lsrl	IMM (8), d3
	addxl	d2, d3
	movel	d3, d0
	moveml	sp@+, d2-d5
	rts

/* X or Y is 0, subnormal, an infinity or a NaN.  */
Lfdiv_special:
	andw	d4, d3
	andw	IMM (0x7f), d0
	andw	IMM (0x7f), d1
	swap	d0
	swap	d1
	cmpw	d4, d2
	jeq	Lfdiv_x_special
	cmpw	d4, d3
	jeq	Lfdiv_y_special
	extl	d2
	extl	d3
	tstw	d3
	jne	2f
	tstl	d1
	jeq	Lfdiv_by_zero
	movew	IMM (0x80), d3
1:	subl	IMM (0x80), d3
	addl	d1, d1
	btst	IMM (23), d1
	jeq	1b
2:	tstw	d2
	jne	4f
	tstl	d0
	jeq	Lfdiv_zero
	movew	IMM (0x80), d2
3:	subl	IMM (0x80), d2
	addl	d0, d0
	btst	IMM (23), d0
	jeq	3b
4:	subl	d3, d2
	addl	IMM (0x3f80 - 0x80), d2
	swap	d0
	swap	d1
	jra	Lfdiv_normal
Lfdiv_x_special:
	tstl	d0
	jne	Lfdiv_nan
	cmpw	d4, d3
	jne	1f			| else infinity / infinity, or Y is a NaN
Lfdiv_nan:
	movel	IMM (0x7fc00000), d0
	moveml	sp@+, d2-d5
	rts
Lfdiv_by_zero:
	tstw	d2
	jne	1f
	tstl	d0
	jeq	Lfdiv_nan
	jra	1f
Lfdiv_infinity:
	movew	a1, d5
	rorw	IMM (1), d5
1:	movew	IMM (0x7f80), d0
	jra	2f
Lfdiv_y_special:
	tstl	d1
	jne	Lfdiv_nan
Lfdiv_zero:
	moveq	IMM (0), d0
2:	andw	IMM (0x8000), d5
	orw	d5, d0
	swap	d0
	clrw	d0
	moveml	sp@+, d2-d5
	rts
#endif /* L_amigaos_divsf3 */

/* The conversions between 32-bit integers, floats and doubles.  The argument
   is in d0, or d0 and d1, and so is the result.  They don't use the FPU: they
   are short, and on a 68000 the test for one would take a tenth of their
   time.  */

/* Shift d0, which isn't 0, left until bit 31 is set, and subtract the number
   of bits from COUNT.  */
	.macro	normalize count=d1
	cmpl	IMM (0x10000), d0
	jcc	1f
	swap	d0
	subw	IMM (16), \count
1:	cmpl	IMM (0x1000000), d0
	jcc	2f
	lsll	IMM (8), d0
	subqw	IMM (8), \count
2:	cmpl	IMM (0x10000000), d0
	jcc	3f
	lsll	IMM (4), d0
	subqw	IMM (4), \count
3:	cmpl	IMM (0x40000000), d0
	jcc	4f
	lsll	IMM (2), d0
	subqw	IMM (2), \count
4:	tstl	d0
	jmi	5f
	addl	d0, d0
	subqw	IMM (1), \count
5:
	.endm

/* Round the mantissa in d0, whose bit 31 is set, to 24 bits, to nearest and
   ties to even, and pack it with the sign and the exponent of bit 31, which
   are in d1.  */
	.macro	pack_float
	addl	IMM (0x80), d0
	jcc	1f
	movel	IMM (0x80000000), d0	| rounded up to the next power of 2
	addqw	IMM (1), d1
	jra	2f
1:	tstb	d0
	jne	2f
	bclr	IMM (8), d0		| a tie: to even
2:	lsrl	IMM (8), d0
	subqw	IMM (1), d1		| the leading bit adds 1 to the exponent
	swap	d1
	clrw	d1
	lsll	IMM (7), d1
	addl	d1, d0
	rts
	.endm

#ifdef L_amigaos_floatsidf
/* d1 = the sign and the exponent of bit 31, d0 = the mantissa from bit 31
   down.  Every integer is exact.  */
	function "@__floatunsidf"
	movew	IMM (0x3ff + 31), d1
	tstl	d0
	jne	Lfloatdf_normalize
	moveq	IMM (0), d1
	rts

	function "@__floatsidf"
	movew	IMM (0x3ff + 31), d1
	tstl	d0
	jgt	Lfloatdf_normalize
	jne	1f
	moveq	IMM (0), d1
	rts
1:	negl	d0
	movew	IMM (0x800 + 0x3ff + 31), d1
Lfloatdf_normalize:
	normalize
	lslw	IMM (4), d1
	swap	d1
	clrw	d1
	movel	d1, a0			| sign and exponent
	movel	d0, d1
	swap	d1
	clrw	d1
	lsll	IMM (5), d1		| the last 11 bits of the mantissa
	swap	d0
	roll	IMM (5), d0
	andl	IMM (0xfffff), d0	| the first 20, without the leading bit
	addl	a0, d0
	rts
#endif /* L_amigaos_floatsidf */

#ifdef L_amigaos_floatsisf
/* d1 = the sign and the exponent of bit 31, d0 = the mantissa from bit 31
   down: 24 bits, and 8 that are rounded off.  */
	function "@__floatunsisf"
	movew	IMM (0x7f + 31), d1
	tstl	d0
	jne	Lfloatsf_normalize
	rts

	function "@__floatsisf"
	movew	IMM (0x7f + 31), d1
	tstl	d0
	jgt	Lfloatsf_normalize
	jne	1f
	rts
1:	negl	d0
	movew	IMM (0x100 + 0x7f + 31), d1
Lfloatsf_normalize:
	normalize
	pack_float
#endif /* L_amigaos_floatsisf */

#ifdef L_amigaos_fixdfsi
/* They truncate.  A number that is too large gives the largest integer of its
   sign, as libgcc's C functions do, and so does a NaN.  A negative number
   gives the same bits unsigned as signed.  */
	function "_d0@__fixunsdfsi"
	tstl	d0
	jmi	Lfixdf
	cmpl	IMM (0x41e00000), d0
	jcs	Lfixdf			| less than 2^31
	cmpl	IMM (0x41f00000), d0
	jcc	1f
	lsll	IMM (8), d0		| the mantissa's first 32 bits
	lsll	IMM (3), d0
	bset	IMM (31), d0
	swap	d1
	lsrw	IMM (5), d1
	orw	d1, d0
	rts
1:	moveq	IMM (-1), d0
	rts

	function "_d0@__fixdfsi"
Lfixdf:	movel	d0, a0			| the sign
	movel	d1, a1
	swap	d0
	movew	d0, d1
	andw	IMM (15), d0
	orw	IMM (16), d0
	swap	d0			| the mantissa's first 21 bits
	andw	IMM (0x7ff0), d1
	subw	IMM (0x3ff0), d1
	jcs	Lfixdf_zero		| less than 1
	cmpw	IMM (21 * 16), d1
	jcc	Lfixdf_large
	lsrw	IMM (4), d1
	negw	d1
	addw	IMM (20), d1
	lsrl	d1, d0
Lfixdf_sign:
	movel	a0, d1
	jpl	1f
	negl	d0
1:	rts
Lfixdf_zero:
	moveq	IMM (0), d0
	rts
/* 2^21 or more: the low long has some of the bits.  */
Lfixdf_large:
	cmpw	IMM (31 * 16), d1
	jcc	Lfixdf_overflow
	lsrw	IMM (4), d1
	subw	IMM (20), d1
	lsll	d1, d0
	movel	d2, sp@-
	movel	a1, d2
	negw	d1
	addw	IMM (32), d1
	lsrl	d1, d2
	orl	d2, d0
	movel	sp@+, d2
	jra	Lfixdf_sign
Lfixdf_overflow:
	movel	IMM (0x7fffffff), d0
	movel	a0, d1
	jpl	1f
	addql	IMM (1), d0
1:	rts
#endif /* L_amigaos_fixdfsi */

#ifdef L_amigaos_fixsfsi
/* As the ones for doubles.  */
	function "_d0@__fixunssfsi"
	tstl	d0
	jmi	Lfixsf
	cmpl	IMM (0x4f000000), d0
	jcs	Lfixsf			| less than 2^31
	cmpl	IMM (0x4f800000), d0
	jcc	1f
	lsll	IMM (8), d0
	bset	IMM (31), d0
	rts
1:	moveq	IMM (-1), d0
	rts

	function "_d0@__fixsfsi"
Lfixsf:	movel	d0, a0			| the sign
	swap	d0
	movew	d0, d1
	andw	IMM (0x7f), d0
	orw	IMM (0x80), d0
	swap	d0			| the mantissa's 24 bits
	andw	IMM (0x7f80), d1
	subw	IMM (0x3f80), d1
	jcs	Lfixsf_zero		| less than 1
	lsrw	IMM (7), d1
	subw	IMM (23), d1
	jgt	Lfixsf_large
	negw	d1
	lsrl	d1, d0
Lfixsf_sign:
	movel	a0, d1
	jpl	1f
	negl	d0
1:	rts
Lfixsf_zero:
	moveq	IMM (0), d0
	rts
Lfixsf_large:				| 2^24 or more
	cmpw	IMM (8), d1
	jcc	Lfixsf_overflow
	lsll	d1, d0
	jra	Lfixsf_sign
Lfixsf_overflow:
	movel	IMM (0x7fffffff), d0
	movel	a0, d1
	jpl	1f
	addql	IMM (1), d0
1:	rts
#endif /* L_amigaos_fixsfsi */

#ifdef L_amigaos_extendsfdf2
/* Every float is exact as a double.  */
	function "_d0@__extendsfdf2"
	movel	d0, d1
	addl	d1, d1			| without the sign
	cmpl	IMM (0xff000000), d1
	jcc	Lextend_special
	cmpl	IMM (0x01000000), d1
	jcs	Lextend_small
	moveq	IMM (7), d1
	andl	d0, d1
	rorl	IMM (3), d1		| the last 3 bits start the low long
	lsrl	IMM (3), d0		| the sign is in bit 28 now
	btst	IMM (28), d0
	jne	1f
	addl	IMM (0x38000000), d0	| (1023 - 127) << 20
	rts
1:	addl	IMM (0xa8000000), d0	| the same, and the sign back in bit 31
	rts
Lextend_special:
	jne	1f
	andl	IMM (0x80000000), d0	| an infinity
	orl	IMM (0x7ff00000), d0
	moveq	IMM (0), d1
	rts
1:	movel	IMM (0x7ff80000), d0
	moveq	IMM (0), d1
	rts
Lextend_small:
	tstl	d1
	jne	1f
	rts				| 0, with its sign
/* Subnormal: d1 is the mantissa, shifted left by 1.  Shift it until its
   leading bit is bit 24.  a0 = the exponent, in units of 16.  */
1:	andl	IMM (0x80000000), d0
	movel	d0, a1
	movew	IMM ((1023 - 126) * 16), a0
2:	subw	IMM (16), a0
	addl	d1, d1
	btst	IMM (24), d1
	jeq	2b
	movel	d1, d0
	lsrl	IMM (4), d0
	andl	IMM (0xfffff), d0
	swap	d0
	addw	a0, d0
	swap	d0
	addl	a1, d0
	rorl	IMM (4), d1
	andl	IMM (0xf0000000), d1
	rts
#endif /* L_amigaos_extendsfdf2 */

#ifdef L_amigaos_truncdfsf2
/* a0 = the high long, for the sign, a1 = the low long.  */
	function "_d0@__truncdfsf2"
	movel	d0, a0
	movel	d1, a1
	addl	d1, d1
	addxl	d0, d0			| the first of 3 bits, and the sign goes
	subl	IMM (0x70200000), d0	| (1023 - 127 + 1) << 21
	cmpl	IMM (0x1fc00000), d0	| 254 - 1 exponents, << 21
	jcc	Ltrunc_range
	addl	d1, d1
	addxl	d0, d0
	addl	d1, d1
	addxl	d0, d0
	tstl	d1			| to nearest, ties to even
	jpl	2f
	addl	d1, d1
	jne	1f
	btst	IMM (0), d0
	jeq	2f
1:	addql	IMM (1), d0		| carries into the exponent if it has to
2:	addl	IMM (0x00800000), d0	| the exponent's 1 from the subl
	movel	a0, d1
	jpl	3f
	bset	IMM (31), d0
3:	rts

/* Too large for a float, an infinity, a NaN, or less than the smallest normal
   float.  */
Ltrunc_range:
	movel	a0, d0
	addl	d0, d0			| without the sign
	cmpl	IMM (0xffe00000), d0
	jhi	Ltrunc_nan
	jne	1f
	movel	a1, d1
	jne	Ltrunc_nan
1:	cmpl	IMM ((1023 + 128) << 21), d0
	jcs	Ltrunc_small
	movel	IMM (0x7f800000), d0	| an infinity
Ltrunc_sign:
	movel	a0, d1
	jpl	1f
	bset	IMM (31), d0
1:	rts
Ltrunc_nan:
	movel	IMM (0x7fc00000), d0
	rts
/* The result is subnormal or 0: the mantissa, with its leading bit, shifted
   right by 926 - exponent, and rounded.  */
Ltrunc_small:
	moveml	d2-d3, sp@-
	swap	d0
	lsrw	IMM (5), d0		| the exponent
	movew	IMM (926), d3
	subw	d0, d3
	movel	a0, d0
	andl	IMM (0xfffff), d0
	bset	IMM (20), d0
	movel	a1, d1
	moveq	IMM (0), d2		| the bits shifted out, and bit 0 for more
	cmpw	IMM (55), d3
	jcs	1f
	moveq	IMM (0), d1		| less than half of the smallest float
	jra	6f
1:	cmpw	IMM (32), d3
	jcs	2f
	movel	d1, d2
	movel	d0, d1
	moveq	IMM (0), d0
	subw	IMM (32), d3
	jeq	4f
2:	lsrl	IMM (1), d0
	roxrl	IMM (1), d1
	roxrl	IMM (1), d2
	jcc	3f
	orw	IMM (1), d2
3:	subqw	IMM (1), d3
	jne	2b
4:	addl	d2, d2
	jcc	6f
	jne	5f
	btst	IMM (0), d1
	jeq	6f
5:	addql	IMM (1), d1
6:	movel	d1, d0
	moveml	sp@+, d2-d3
	jra	Ltrunc_sign
#endif /* L_amigaos_truncdfsf2 */

/* The conversions between long long, floats and doubles.  The long long is in
   d0 and d1, high long first.  */

/* Shift d0:d1, with d0 not 0, left until bit 63 is set, and subtract the
   number of bits from a0.  Changes d2 and d3.  */
	.macro	normalize64
	moveq	IMM (0), d2
	normalize d2
	addw	d2, a0
	negw	d2
	movel	d1, d3
	lsll	d2, d1
	negw	d2
	addw	IMM (32), d2
	lsrl	d2, d3			| by 32, to 0, if there was nothing to shift
	orl	d3, d0
	.endm

#ifdef L_amigaos_floatdidf
/* a0 = the sign and the exponent of bit 63.  A number of up to 32 bits takes
   the conversion of unsigned long, which is exact.  */
	function "_d0@__floatdidf"
	tstl	d0
	jpl	Lfloatdidf_unsigned
	negl	d1
	negxl	d0
	tstl	d0
	jne	1f
	movel	d1, d0
	jsr	"@__floatunsidf"
	bset	IMM (31), d0
	rts
1:	movew	IMM (0x800 + 0x3ff + 63), a0
	jra	Lfloatdidf_wide

	function "_d0@__floatundidf"
Lfloatdidf_unsigned:
	tstl	d0
	jne	1f
	movel	d1, d0
	jmp	"@__floatunsidf"
1:	movew	IMM (0x3ff + 63), a0
Lfloatdidf_wide:
	movel	d2, a1
	movel	d3, sp@-
	normalize64
	moveq	IMM (0), d2		| 53 bits stay, 11 are rounded off
	addl	IMM (0x400), d1
	addxl	d2, d0
	jcc	1f
	bset	IMM (31), d0		| rounded up to the next power of 2
	addqw	IMM (1), a0
1:	movew	d1, d3
	andw	IMM (0x7ff), d3
	jne	2f
	bclr	IMM (11), d1		| a tie: to even
2:	lsrl	IMM (8), d1
	lsrl	IMM (3), d1
	movel	d0, d3
	swap	d3
	clrw	d3
	lsll	IMM (5), d3
	orl	d3, d1			| the low long: 11 bits of d0, 21 of d1
	lsrl	IMM (8), d0
	lsrl	IMM (3), d0
	movew	a0, d2
	subqw	IMM (1), d2		| the leading bit adds 1 to the exponent
	lslw	IMM (4), d2
	swap	d2
	clrw	d2
	addl	d2, d0
	movel	sp@+, d3
	movel	a1, d2
	rts
#endif /* L_amigaos_floatdidf */

#ifdef L_amigaos_floatdisf
/* The same for a float, which keeps 24 bits.  Of the 40 that are rounded
   off, the last 32 only matter if they aren't all 0.  */
	function "_d0@__floatdisf"
	tstl	d0
	jpl	Lfloatdisf_unsigned
	negl	d1
	negxl	d0
	tstl	d0
	jne	1f
	movel	d1, d0
	jsr	"@__floatunsisf"
	bset	IMM (31), d0
	rts
1:	movew	IMM (0x100 + 0x7f + 63), a0
	jra	Lfloatdisf_wide

	function "_d0@__floatundisf"
Lfloatdisf_unsigned:
	tstl	d0
	jne	1f
	movel	d1, d0
	jmp	"@__floatunsisf"
1:	movew	IMM (0x7f + 63), a0
Lfloatdisf_wide:
	movel	d2, a1
	movel	d3, sp@-
	normalize64
	movel	sp@+, d3
	movel	a1, d2
	tstl	d1
	jeq	1f
	orb	IMM (1), d0
1:	movew	a0, d1
	pack_float
#endif /* L_amigaos_floatdisf */

#ifdef L_amigaos_fixdfdi
/* They truncate, and treat a number out of range as the conversions to long
   do.  */
	function "_d0@__fixunsdfdi"
	tstl	d0
	jmi	Lfixdfdi
	cmpl	IMM (0x43e00000), d0
	jcs	Lfixdfdi		| less than 2^63
	cmpl	IMM (0x43f00000), d0
	jcc	1f
	lsll	IMM (8), d0		| the mantissa, shifted left by 11
	lsll	IMM (3), d0
	bset	IMM (31), d0
	movel	d1, a0
	swap	d1
	lsrw	IMM (5), d1
	orw	d1, d0
	movel	a0, d1
	lsll	IMM (8), d1
	lsll	IMM (3), d1
	rts
1:	moveq	IMM (-1), d0
	moveq	IMM (-1), d1
	rts

/* a0 = the high long, for the sign.  d0:d1 = the mantissa, of 53 bits, which
   is shifted right by 52 - exponent, or left.  */
	function "_d0@__fixdfdi"
Lfixdfdi:
	movel	d0, a0
	movel	d2, a1
	swap	d0
	movew	d0, d2
	andw	IMM (15), d0
	orw	IMM (16), d0
	swap	d0
	andw	IMM (0x7ff0), d2
	subw	IMM (0x3ff0), d2
	jcs	Lfixdfdi_zero		| less than 1
	lsrw	IMM (4), d2
	subw	IMM (52), d2
	jgt	Lfixdfdi_large
	negw	d2
	cmpw	IMM (32), d2
	jcs	1f
	subw	IMM (32), d2		| less than 2^21: the high long is 0
	movel	d0, d1
	lsrl	d2, d1
	moveq	IMM (0), d0
	jra	Lfixdfdi_sign
1:	movel	d3, sp@-
	movel	d0, d3
	lsrl	d2, d0
	lsrl	d2, d1
	negw	d2
	addw	IMM (32), d2
	lsll	d2, d3			| by 32, to 0, if the exponent is 52
	orl	d3, d1
	movel	sp@+, d3
Lfixdfdi_sign:
	movel	a0, d2
	jpl	1f
	negl	d1
	negxl	d0
1:	movel	a1, d2
	rts
Lfixdfdi_large:				| 2^53 or more
	cmpw	IMM (11), d2
	jcc	Lfixdfdi_overflow
	movel	d3, sp@-
	movel	d1, d3
	lsll	d2, d0
	lsll	d2, d1
	negw	d2
	addw	IMM (32), d2
	lsrl	d2, d3
	orl	d3, d0
	movel	sp@+, d3
	jra	Lfixdfdi_sign
Lfixdfdi_overflow:
	movel	a1, d2
	movel	a0, d0
	jmi	1f
	movel	IMM (0x7fffffff), d0
	moveq	IMM (-1), d1
	rts
1:	movel	IMM (0x80000000), d0
	moveq	IMM (0), d1
	rts
Lfixdfdi_zero:
	movel	a1, d2
	moveq	IMM (0), d0
	moveq	IMM (0), d1
	rts
#endif /* L_amigaos_fixdfdi */

#ifdef L_amigaos_fixsfdi
/* As the ones for doubles.  */
	function "_d0@__fixunssfdi"
	tstl	d0
	jmi	Lfixsfdi
	cmpl	IMM (0x5f000000), d0
	jcs	Lfixsfdi		| less than 2^63
	cmpl	IMM (0x5f800000), d0
	jcc	1f
	lsll	IMM (8), d0
	bset	IMM (31), d0
	moveq	IMM (0), d1
	rts
1:	moveq	IMM (-1), d0
	moveq	IMM (-1), d1
	rts

/* a0 = the float, for the sign.  d0 = the mantissa, of 24 bits, which is
   shifted right by 23 - exponent, or left.  */
	function "_d0@__fixsfdi"
Lfixsfdi:
	movel	d0, a0
	swap	d0
	movew	d0, d1
	andw	IMM (0x7f), d0
	orw	IMM (0x80), d0
	swap	d0
	andw	IMM (0x7f80), d1
	subw	IMM (0x3f80), d1
	jcs	Lfixsfdi_zero		| less than 1
	lsrw	IMM (7), d1
	subw	IMM (23), d1
	jgt	Lfixsfdi_large
	negw	d1
	lsrl	d1, d0
	movel	a0, d1
	jpl	1f
	negl	d0
1:	movel	d0, d1
	addl	d0, d0
	subxl	d0, d0			| the high long is the sign
	rts
Lfixsfdi_large:				| 2^24 or more
	cmpw	IMM (40), d1
	jcc	Lfixsfdi_overflow
	movel	d2, a1
	movew	d1, d2
	movel	d0, d1
	cmpw	IMM (32), d2
	jcs	1f
	subw	IMM (32), d2		| 2^55 or more: the low long is 0
	lsll	d2, d0
	moveq	IMM (0), d1
	jra	2f
1:	lsll	d2, d1
	negw	d2
	addw	IMM (32), d2
	lsrl	d2, d0
2:	movel	a0, d2
	jpl	3f
	negl	d1
	negxl	d0
3:	movel	a1, d2
	rts
Lfixsfdi_overflow:
	movel	a0, d0
	jmi	1f
	movel	IMM (0x7fffffff), d0
	moveq	IMM (-1), d1
	rts
1:	movel	IMM (0x80000000), d0
	moveq	IMM (0), d1
	rts
Lfixsfdi_zero:
	moveq	IMM (0), d0
	moveq	IMM (0), d1
	rts
#endif /* L_amigaos_fixsfdi */
