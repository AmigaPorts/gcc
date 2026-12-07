/* On the 68000, -Os allocates registers in order of priority, and -O2
   by Chaitin-Briggs coloring, which pops allocnos from a stack.  */
/* { dg-do compile } */
/* { dg-options "-m68000 -Os -fdump-rtl-ira-details" } */

int
f (int a, int b)
{
  return a * 3 + b;
}

/* { dg-final { scan-rtl-dump-not "Popping" "ira" } } */
