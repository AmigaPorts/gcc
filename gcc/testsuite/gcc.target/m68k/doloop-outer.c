/* A loop that holds another loop counts down with dbra as well, instead
   of comparing its counter with the limit.  */
/* { dg-do compile } */
/* { dg-options "-O2 -m68000" } */
/* { dg-final { scan-assembler-times "dbra" 3 } } */
/* { dg-final { scan-assembler-not "cmp" } } */

void
f (short *p, const short *q, unsigned int n, unsigned int m)
{
  unsigned int i, j;
  for (i = 0; i < n; i++)
    {
      for (j = 0; j < m; j++)
	p[j] += q[j];
      p += m;
    }
}
