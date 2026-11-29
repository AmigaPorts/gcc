/* { dg-do compile } */
/* { dg-options "-O2 -mbranch-layout=emu68 -mbranch-layout-probability=100" } */

/* The back edge is not taken with a probability of 100%.  */

#include "branch-layout-emu68.h"

/* { dg-final { scan-assembler {\tjne} } } */
/* { dg-final { scan-assembler-not {\tjra} } } */
