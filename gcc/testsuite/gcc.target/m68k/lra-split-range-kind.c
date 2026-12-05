/* The split of a pseudo around a cold reload is made after inheritance.
   It must not ask need_for_call_save_p whether it is a caller save: that
   reads usage_insns, which lra_inheritance has freed, and the same source
   then gave two different outputs, with a split or with a save, from run
   to run.  */
/* { dg-do compile } */
/* { dg-options "-m68060 -O2 -fdump-rtl-reload" } */

#include "../../gcc.c-torture/execute/pr68250.c"

/* { dg-final { scan-rtl-dump {Splitting a hard reg after assignment #1: \*+\s+\(+\s+Creating newreg=[0-9]+ from oldreg=[0-9]+, assigning class [A-Z_]+ to split} "reload" } } */
/* { dg-final { scan-rtl-dump-not {Splitting a hard reg after assignment #[0-9]+: \*+\s+\(+\s+Creating newreg=[0-9]+, assigning class NO_REGS to save} "reload" } } */
