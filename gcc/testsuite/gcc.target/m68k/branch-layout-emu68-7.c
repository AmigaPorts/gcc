/* { dg-do compile } */
/* { dg-options "-Os -mbranch-layout=emu68" } */

/* A function that is optimized for size stays as it is.  */

#include "branch-layout-emu68.h"

/* { dg-final { scan-assembler {\tjne} } } */
/* { dg-final { scan-assembler-not {\tjra} } } */
