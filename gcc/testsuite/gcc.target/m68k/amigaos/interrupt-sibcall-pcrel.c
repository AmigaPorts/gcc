/* An interrupt handler restores every register it used before it leaves,
   the call-clobbered ones too.  With -m68000 -mpcrel a direct call is
   made through a0, so as a tail call the restore of a0 came between the
   load of the target and the jump:

	move.l a0,-(sp)
	move.l (sp)+,a0
	jmp (a0)

   Such a call stays a normal call.  */

/* { dg-do compile } */
/* { dg-options "-m68000 -O2 -fomit-frame-pointer -mpcrel" } */

__attribute__ ((interrupt)) void target_irq (void);

__attribute__ ((interrupt)) void
wrap_irq (void)
{
  target_irq ();
}

/* { dg-final { scan-assembler-not {jmp \(a[01]\)} } } */
/* { dg-final { scan-assembler {lea \(_target_irq:w,pc\),a0} } } */
/* { dg-final { scan-assembler {jsr \(a0\)} } } */
/* { dg-final { scan-assembler {\trte} } } */
