/* On the 68000 a comparison as a value is the register cleared, the
   comparison, Scc and neg.b, and not Scc, ext.w, ext.l and neg.l.  */
/* { dg-do compile } */
/* { dg-options "-m68000 -O2 -fomit-frame-pointer" } */

int
nonzero (int a)
{
  return !!a;
}

int
less (int a, int b)
{
  return a < b;
}

/* { dg-final { scan-assembler-times "neg\\.b" 2 } } */
/* { dg-final { scan-assembler-times "moveq #0" 2 } } */
/* { dg-final { scan-assembler-not "ext\\.l" } } */
