/* With -fbaserel for the 68000 a direct call was made through a register.
   An interrupt handler restores every register it used before it leaves,
   so as a tail call the restore of a0 came between the load of the target
   and the jump, and the handler jumped to the a0 of the interrupted code:

	move.l a0,-(sp)
	move.l (sp)+,a0
	jmp (a0)

   The call is direct now and the handler has nothing to save.  */

/* { dg-do compile } */
/* { dg-options "-m68000 -O2 -fomit-frame-pointer -fbaserel" } */

__attribute__ ((interrupt)) void target_irq (void);
void target (void);

__attribute__ ((interrupt)) void
wrap_irq (void)
{
  target_irq ();
}

/* A call to a normal function is no tail call: it returns with rte.  */
__attribute__ ((interrupt)) void
wrap_plain (void)
{
  target ();
}

/* { dg-final { scan-assembler-times {\tjra _target_irq} 1 } } */
/* { dg-final { scan-assembler-times {\tjsr _target\n} 1 } } */
/* { dg-final { scan-assembler-times {\trte} 1 } } */
/* { dg-final { scan-assembler-not {j(mp|sr) \(a[0-7]\)} } } */
/* { dg-final { scan-assembler-not {a0,-\(sp\)} } } */
