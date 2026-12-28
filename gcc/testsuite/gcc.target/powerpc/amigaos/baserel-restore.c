/* The implicit call in a baserel_restore prologue clobbers LR even if
   the function body is a leaf.  */
/* { dg-do compile } */
/* { dg-options "-O2 -mbaserel -fshrink-wrap-separate" } */

__attribute__ ((baserel_restore))
int
restore_leaf (int a)
{
  return a + 4;
}

/* { dg-final { scan-assembler "mflr" } } */
/* { dg-final { scan-assembler "bl __baserel_get_addr" } } */
/* { dg-final { scan-assembler "mtlr" } } */
