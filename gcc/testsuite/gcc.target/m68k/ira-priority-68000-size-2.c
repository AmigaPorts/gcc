/* The allocation in order of priority is an option of each function: with
   -m68000 -Os a function that optimizes for speed gets the coloring, which
   prints "Popping", and one that optimizes for size in a file compiled
   with -O2 gets the priority allocation.  */
/* { dg-do compile } */
/* { dg-options "-m68000 -Os -fdump-rtl-ira-details" } */

__attribute__ ((optimize ("O2"))) int
speed (int a, int b)
{
  return a * 3 + b;
}

/* { dg-final { scan-rtl-dump-times "Popping" 3 "ira" } } */
