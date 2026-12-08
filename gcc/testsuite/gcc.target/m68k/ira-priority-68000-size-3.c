/* The other way round: in a file compiled with -m68000 -O2, a function
   that optimizes for size gets the allocation in order of priority, which
   does not print "Popping".  */
/* { dg-do compile } */
/* { dg-options "-m68000 -O2 -fdump-rtl-ira-details" } */

__attribute__ ((optimize ("Os"))) int
size (int a, int b)
{
  return a * 3 + b;
}

/* { dg-final { scan-rtl-dump-not "Popping" "ira" } } */
