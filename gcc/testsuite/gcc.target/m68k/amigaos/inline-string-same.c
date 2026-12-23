/* inline-string-same-run.c really has the two loops at -O1.  */

/* { dg-do compile } */
/* { dg-options "-O1 -fno-tree-ccp -fno-tree-fre -fno-tree-forwprop -fno-tree-dominator-opts -fno-tree-copy-prop" } */

#include "inline-string-same-run.c"

/* { dg-final { scan-assembler-times {cmp\.b d[0-7],d[0-7]} 2 } } */
/* { dg-final { scan-assembler-times {dbne} 1 } } */
