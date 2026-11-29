/* { dg-do compile } */
/* { dg-options "-O2 -mbranch-layout=default" } */

/* -mbranch-layout=default changes nothing.  */

#include "branch-layout-emu68.h"

/* { dg-final { scan-assembler {\tjne} } } */
/* { dg-final { scan-assembler-not {\tjra} } } */
