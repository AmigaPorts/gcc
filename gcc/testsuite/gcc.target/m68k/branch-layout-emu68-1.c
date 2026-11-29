/* { dg-do compile } */
/* { dg-options "-O2 -mbranch-layout=emu68" } */

/* The back edge of a loop that is longer than the range of the translator
   becomes the inverse branch around an unconditional jump.  */

#include "branch-layout-emu68.h"

/* { dg-final { scan-assembler {\tjeq (\.?L[0-9]+)\n\tjra \.?L[0-9]+\n\1:} } } */
/* { dg-final { scan-assembler-not {\tjne} } } */
