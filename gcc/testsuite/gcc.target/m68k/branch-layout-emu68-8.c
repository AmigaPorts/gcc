/* { dg-do compile } */
/* { dg-options "-O2 -mbranch-layout=emu68 -mbranch-layout-range=4096" } */

/* With a range of 4096 bytes the long loop is in the range.  */

#include "branch-layout-emu68.h"

/* { dg-final { scan-assembler {\tjne} } } */
/* { dg-final { scan-assembler-not {\tjra} } } */
