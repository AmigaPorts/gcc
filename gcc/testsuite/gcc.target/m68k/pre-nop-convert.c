/* PRE inserts no PHI for a conversion that does not change the value's
   bits, as (size_t) best below: computing it again is free, and the PHI
   needs a copy inside the loop (zlib's longest_match).  */
/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-pre-details" } */
/* { dg-final { scan-tree-dump-not "Found partial redundancy for expression .nop_expr" "pre" } } */

typedef __SIZE_TYPE__ size_t;

size_t
f (const unsigned char *w, const unsigned short *prev, unsigned int cur,
   unsigned int limit, int chain, int best, size_t avail)
{
  do
    {
      if (w[cur + best] == w[best])
	best = cur & 0x7f;
      cur = prev[cur & 0xff];
    }
  while (cur > limit && --chain != 0);
  if ((size_t) best <= avail)
    return (size_t) best;
  return avail;
}
