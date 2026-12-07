/* At -Os from the 68020 on, a multiplication that needs more than one
   addition as a chain stays muls.l, and a division by a constant that is
   no power of two stays divs.l: there the instruction is the shorter
   code.  */
/* { dg-do compile } */
/* { dg-options "-m68030 -Os" } */

int
m100 (int e)
{
  return e * 100;
}

int
d10 (int e)
{
  return e / 10;
}

/* { dg-final { scan-assembler-times "muls\\.l" 1 } } */
/* { dg-final { scan-assembler-times "divs\\.l" 1 } } */
