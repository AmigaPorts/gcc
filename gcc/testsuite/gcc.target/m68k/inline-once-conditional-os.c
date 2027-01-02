/* At -Os, keep the size saving from eliminating the out-of-line copy.  */
/* { dg-do compile } */
/* { dg-options "-Os -m68040 -fno-inline-small-functions -fdump-tree-optimized" } */
/* { dg-final { scan-tree-dump-not { = refill \(} "optimized" } } */

#include "inline-once-conditional.c"
