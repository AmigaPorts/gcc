/* { dg-do compile } */
/* { dg-options "-O2" } */

/* Without -mbranch-layout=emu68 the loop ends with the conditional
   branch.  */

#include "branch-layout-emu68.h"

/* { dg-final { scan-assembler {\tjne} } } */
/* { dg-final { scan-assembler-not {\tjra} } } */
