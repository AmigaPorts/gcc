/* Check that a libgcc helper changes only d0, d1, a0 and a1: call it with
   canaries in all other registers, and compare them afterwards.  */

typedef unsigned long u32;

struct call
{
  void (*helper) (void);
  /* For d0, d1, a0 and a1.  */
  u32 args[4];
  /* After the call: d2-d7/a2-a6, and fp2-fp7.  */
  u32 regs[11];
  u32 fp_regs[6][3];
  /* a4 before the call.  */
  u32 a4;
};

#ifdef __HAVE_68881__
#define FPU(INSN) INSN "\n"
#else
#define FPU(INSN)
#endif

/* a4 keeps its value: it may be the base of the program's data, which the
   helpers of a C library use.  The value is recorded here, as the compiler
   may use a4 for something else in the caller.  The call is an rts to the
   helper, as no register is left for its address.  */
__asm__ ("\n\
	.text\n\
	.even\n\
	.globl	_call_with_canaries\n\
_call_with_canaries:\n\
	move.l	4(sp),a0\n\
	move.l	a4,136(a0)\n\
	movem.l	d2-d7/a2-a6,-(sp)\n"
	FPU ("	fmovem.x fp2-fp7,-(sp)")
	FPU ("	lea	_fp_canaries(pc),a1")
	FPU ("	fmovem.x (a1)+,fp2-fp7")
"	move.l	a0,-(sp)\n\
	pea	1f(pc)\n\
	move.l	(a0),-(sp)\n\
	movem.l	_canaries(pc),d2-d7/a2-a3/a5-a6\n\
	movem.l	4(a0),d0/d1/a0/a1\n\
	rts\n\
1:	move.l	(sp)+,a0\n\
	movem.l	d2-d7/a2-a6,20(a0)\n"
	FPU ("	fmovem.x fp2-fp7,64(a0)")
	FPU ("	fmovem.x (sp)+,fp2-fp7")
"	movem.l	(sp)+,d2-d7/a2-a6\n\
	rts\n\
_canaries:\n\
	.long	0xd2d20002,0xd3d30003,0xd4d40004,0xd5d50005,0xd6d60006\n\
	.long	0xd7d70007,0xa2a2000a,0xa3a3000b,0xa5a5000d,0xa6a6000e\n\
_fp_canaries:\n\
	.long	0x40000000,0xf2f20002,0x2,0x40010000,0xf3f30003,0x3\n\
	.long	0x40020000,0xf4f40004,0x4,0x40030000,0xf5f50005,0x5\n\
	.long	0x40040000,0xf6f60006,0x6,0x40050000,0xf7f70007,0x7\n");

extern __stdargs void call_with_canaries (struct call *);

static void
check_preserved (void (*helper) (void), u32 d0, u32 d1, u32 a0, u32 a1)
{
  struct call c = { helper, { d0, d1, a0, a1 } };

  call_with_canaries (&c);

  const u32 expected[11] = {
    0xd2d20002, 0xd3d30003, 0xd4d40004, 0xd5d50005, 0xd6d60006, 0xd7d70007,
    0xa2a2000a, 0xa3a3000b, c.a4, 0xa5a5000d, 0xa6a6000e
  };
  for (int i = 0; i < 11; i++)
    if (c.regs[i] != expected[i])
      __builtin_abort ();

#ifdef __HAVE_68881__
  for (u32 i = 0; i < 6; i++)
    if (c.fp_regs[i][0] != 0x40000000 + (i << 16)
	|| c.fp_regs[i][1] != 0xf2f20002 + i * 0x01010001
	|| c.fp_regs[i][2] != i + 2)
      __builtin_abort ();
#endif
}
