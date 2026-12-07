/* The index of a table is known to fit in 16 bits here, and its scale was
   made a widening multiplication, unsigned short w* 2.  That is expanded
   as a shift of the index, narrowed and extended again: one more and.l
   #65535 in the loop.  A multiplication by a power of 2 stays as it is.  */
/* { dg-do compile } */
/* { dg-options "-Os -m68020 -fomit-frame-pointer -fdump-tree-optimized" } */
/* { dg-final { scan-tree-dump-not { w\* } "optimized" } } */
/* { dg-final { scan-assembler-not {\tmove\.w d[0-7],d[0-7]\n} } } */


struct state { unsigned short *prev; unsigned mask; };

static unsigned __attribute__ ((noinline))
chain (struct state *s, unsigned cur, unsigned limit, unsigned n)
{
  do
    cur = s->prev[cur & s->mask];
  while (cur > limit && --n != 0);
  return cur;
}

unsigned
first (struct state *s, unsigned short *head, unsigned h, unsigned n)
{
  return chain (s, head[h], 5, n);
}
