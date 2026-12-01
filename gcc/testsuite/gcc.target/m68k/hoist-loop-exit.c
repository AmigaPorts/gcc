/* Code hoisting moves nothing into the block that tests for the loop
   exit: it would save no time there, and the hoisted values would stay
   live across the loop and spill (the AES round loop).  */
/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-pre-details" } */
/* { dg-final { scan-tree-dump-not "for code hoisting" "pre" } } */

unsigned int
g (const unsigned int *t0, const unsigned int *t1, const unsigned int *rk,
   unsigned int s0, unsigned int s1, int r)
{
  unsigned int a, b;
  for (;;)
    {
      a = t0[s0 >> 24] ^ t1[(s1 >> 16) & 0xff] ^ rk[4];
      b = t0[s1 >> 24] ^ t1[(s0 >> 16) & 0xff] ^ rk[5];
      rk += 8;
      if (--r == 0)
	break;
      s0 = t0[a >> 24] ^ t1[(b >> 16) & 0xff] ^ rk[0];
      s1 = t0[b >> 24] ^ t1[(a >> 16) & 0xff] ^ rk[1];
    }
  return (t0[a >> 24] & 0xff000000) ^ (t1[(b >> 16) & 0xff] & 0xff0000)
	 ^ (t0[b >> 24] & 0xff00) ^ (t1[(a >> 16) & 0xff] & 0xff) ^ rk[0];
}
