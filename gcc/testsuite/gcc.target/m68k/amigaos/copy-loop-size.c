/* { dg-do compile } */
/* { dg-options "-Os -m68000 -fomit-frame-pointer" } */
/* A constant copy that needs a loop was a call to memcpy at -Os:
   3 pushes, jsr and the pop, 18 bytes or more.  The loop is two moves and
   dbra, 10 bytes with its counter, or 4 moves when no single moves remain
   behind them.  It is also several times faster.  copy40 is five
   iterations of two moves.  */

struct block32 { long v[8]; };
struct block40 { long v[10]; };
struct block64 { long v[16]; };
struct block70 { char v[70]; };

void
copy32 (struct block32 *d, const struct block32 *s)
{
  *d = *s;
}

void
copy40 (struct block40 *d, const struct block40 *s)
{
  *d = *s;
}

void
copy64 (struct block64 *d, const struct block64 *s)
{
  *d = *s;
}

/* A byte aligned block cannot use long moves on the 68000, but the loop
   of byte moves is still shorter than the call.  It is more than the 64
   bytes that a byte loop moves two at a time, so it is four moves per
   iteration and two single moves behind them.  */

void
copy70 (struct block70 *d, const struct block70 *s)
{
  *d = *s;
}

/* { dg-final { scan-assembler-times {move\.l \(a[01]\)\+,\(a[01]\)\+\n} 10 } } */
/* { dg-final { scan-assembler-times {move\.b \(a[01]\)\+,\(a[01]\)\+\n} 6 } } */
/* { dg-final { scan-assembler-times "dbra" 4 } } */
/* { dg-final { scan-assembler-not "_memcpy" } } */
