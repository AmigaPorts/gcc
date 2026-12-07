/* A loop that uses its index as a value keeps the index in a register
   beside the counter of dbra.  IVOPTs took the index from the counter,
   n - counter, with a move and a subtraction in every iteration.  */
/* { dg-do compile } */
/* { dg-options "-m68000 -O2 -fomit-frame-pointer" } */

void
fill (int *p, int n)
{
  for (int i = 0; i < n; i++)
    p[i] = i;
}

/* { dg-final { scan-assembler "dbra" } } */
/* { dg-final { scan-assembler "addq\\.l #1,d\[0-7\]" } } */
/* { dg-final { scan-assembler-not "sub\\.l d\[0-7\],d\[0-7\]" } } */
