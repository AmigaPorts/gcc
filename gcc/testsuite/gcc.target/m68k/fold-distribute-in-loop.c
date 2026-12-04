/* (A | B) & (A | C) -> A | (B & C) with A from the loop and B, C
   invariant: one operation per iteration instead of three.  Loop
   invariant motion moves B & C out, so the simplification is done in
   the loop as well.  The two ORs are separate statements, so forwprop
   simplifies them inside the loop.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-optimized" } */

static inline unsigned
or_ (unsigned a, unsigned b)
{
  return a | b;
}

unsigned
f (const unsigned *p, int n, unsigned b, unsigned c)
{
  unsigned s = 0;
  for (int i = 0; i < n; i++)
    {
      unsigned a = p[i];
      unsigned x = or_ (a, b);
      unsigned y = or_ (a, c);
      s += x & y;
    }
  return s;
}

/* { dg-final { scan-tree-dump-times " \\| " 1 "optimized" } } */
/* { dg-final { scan-tree-dump "\[bc\]_\[0-9\]+\\(D\\) & \[bc\]_\[0-9\]+\\(D\\)" "optimized" } } */
