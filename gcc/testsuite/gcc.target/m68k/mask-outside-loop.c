/* The mask is computed before the loop and used in a block that the loop
   does not always execute.  Folding x & ((1 << b) - 1) into
   x & ~(-1 << b) at the use would compute the mask in each iteration.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-optimized" } */
/* { dg-final { scan-tree-dump-not "4294967295 <<" "optimized" } } */

unsigned int
f (const unsigned int *p, unsigned int n, unsigned int b, unsigned int c)
{
  unsigned int mask = (1U << b) - 1;
  unsigned int s = 0;
  for (unsigned int i = 0; i < n; i++)
    if (p[i] & c)
      s += p[i] & mask;
  return s;
}
