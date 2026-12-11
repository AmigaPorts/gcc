/* dimode-spill-040.c when tuning for the 68060, which also reads a spilled
   64-bit value from its stack slot.  */

/* { dg-do compile } */
/* { dg-options "-m68060 -O2 -fomit-frame-pointer -fdump-rtl-reload" } */

#include "dimode-spill-040.c"

/* { dg-final { scan-rtl-dump "Rejecting inheritance for \[0-9\]+ because only part of it is accessed" "reload" } } */
/* No spilled value is reloaded from the stack into an address register,
   by move.l or by movem.l.  */
/* { dg-final { scan-assembler-not {(move|movem)\.l -?[0-9]*\(sp\),a[0-7]} } } */
