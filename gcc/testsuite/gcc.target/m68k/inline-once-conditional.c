/* Exercise the called-once inliner in isolation.  Reading the next
   symbol should not pay for the register saves of a rare refill.  */
/* { dg-do compile } */
/* { dg-options "-O2 -m68040 -fno-inline-small-functions -fdump-tree-optimized" } */
/* { dg-final { scan-tree-dump-times { = refill \(} 1 "optimized" } } */

extern unsigned read_bits (unsigned);
extern void build_table (unsigned *, unsigned);

static unsigned
refill (unsigned *table)
{
  unsigned count = read_bits (16);
  unsigned n = read_bits (8);
  for (unsigned i = 0; i < n; ++i)
    {
      unsigned len = read_bits (3);
      if (len == 7)
	while (read_bits (1))
	  ++len;
      table[i] = len;
    }
  build_table (table, n);
  return count;
}

unsigned
next_symbol (unsigned *table, unsigned *remaining)
{
  if (*remaining == 0)
    *remaining = refill (table);
  --*remaining;
  return table[read_bits (8)];
}
