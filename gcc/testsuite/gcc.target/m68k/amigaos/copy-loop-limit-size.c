/* { dg-do compile } */
/* { dg-options "-Os -m68000 -fomit-frame-pointer" } */
/* At -Os a byte aligned copy on the 68000 is a loop of byte moves for at
   most 64 iterations: above that memcpy, which aligns its pointers and
   moves longs, is several times faster for a few bytes more code.  */

void
copy256 (char *d, const char *s)
{
  __builtin_memcpy (d, s, 256);	/* 64 iterations of 4 byte moves.  */
}

void
copy260 (char *d, const char *s)
{
  __builtin_memcpy (d, s, 260);	/* 65 iterations: a call.  */
}

/* A word aligned block goes up to the 65536 iterations of the dbra
   counter.  140001 longs are more than that with two moves per
   iteration, so the loop moves four and one single move follows it,
   rather than a call.  */

struct big { long v[140001]; };

void
copybig (struct big *d, const struct big *s)
{
  *d = *s;
}

/* { dg-final { scan-assembler-times {move\.b \(a[01]\)\+,\(a[01]\)\+\n} 4 } } */
/* { dg-final { scan-assembler-times {move\.l \(a[01]\)\+,\(a[01]\)\+\n} 5 } } */
/* { dg-final { scan-assembler-times "dbra" 2 } } */
/* { dg-final { scan-assembler-times "_memcpy" 1 } } */
