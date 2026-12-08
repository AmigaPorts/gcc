/* At -O3 the early-inlining limit of the m68k is 160: a callee of size 80
   is inlined early, twice.  */
/* { dg-do compile } */
/* { dg-options "-O3 -fdump-tree-einline-details" } */
/* { dg-final { scan-tree-dump-times "Inlining big\\S* into a" 2 "einline" } } */

int g[64];

static int
big (int *p, int n)
{
  int s = 0;
  for (int i = 0; i < n; i++)
    s += p[i] * g[i & 63] + (p[i] >> 3) - g[(i + 7) & 63];
  for (int i = 0; i < n; i += 2)
    s ^= p[i] + g[i & 31];
  for (int i = 1; i < n; i += 3)
    s -= p[i] * g[(i + 5) & 63] + (p[i] << 2);
  for (int i = n; i > 0; i -= 2)
    s += (p[i - 1] ^ g[i & 15]) + (p[i - 1] >> 5) * g[(i + 3) & 63];
  for (int i = 0; i < n; i += 5)
    s ^= (p[i] + g[(i + 9) & 63]) * (p[i] - g[(i + 1) & 31]);
  return s;
}

int
a (int *p)
{
  return big (p, 10) + big (p + 1, 20);
}
