/* A function with optimize ("O2") in a file built with -O1 gets the larger
   early-inlining limit that -O2 gives on m68k.  */
/* { dg-do compile } */
/* { dg-options "-O1 -fdump-tree-einline-details" } */
/* { dg-final { scan-tree-dump-times "Inlining work\\S* into a" 2 "einline" } } */

int g[64];

static int
work (int *p, int n)
{
  int s = 0;
  for (int i = 0; i < n; i++)
    s += p[i] * g[i & 63] + (p[i] >> 3) - g[(i + 7) & 63];
  for (int i = 0; i < n; i += 2)
    s ^= p[i] + g[i & 31];
  return s;
}

__attribute__ ((optimize ("O2"))) int
a (int *p)
{
  return work (p, 10) + work (p + 1, 20);
}

int
b (int *p)
{
  return work (p, 30) + work (p + 2, 40) + work (p, 5);
}
