/* The two-move loop of -Os with a single move behind it, for longs and
   for bytes, and the last count of longs that it reaches: 131073 longs
   are 65536 iterations, the whole range of the dbra counter, and one
   single move.  One long more and the loop has four moves.  */
/* { dg-do compile } */
/* { dg-options "-Os -m68000 -fomit-frame-pointer" } */

struct block44 { long v[11]; };
struct block47 { char v[47]; };
struct last2 { long v[131073]; };
struct first4 { long v[131074]; };

void
copy44 (struct block44 *d, const struct block44 *s)
{
  *d = *s;	/* moveq #4: 5 iterations of 2 longs, and 1 long.  */
}

void
copy47 (struct block47 *d, const struct block47 *s)
{
  *d = *s;	/* moveq #22: 23 iterations of 2 bytes, and 1 byte.  */
}

void
copylast2 (struct last2 *d, const struct last2 *s)
{
  *d = *s;	/* 65536 iterations of 2 longs, and 1 long.  */
}

void
copyfirst4 (struct first4 *d, const struct first4 *s)
{
  *d = *s;	/* 32768 iterations of 4 longs, and 2 longs.  */
}

/* { dg-final { scan-assembler-times {move\.l \(a[01]\)\+,\(a[01]\)\+\n} 12 } } */
/* { dg-final { scan-assembler-times {move\.b \(a[01]\)\+,\(a[01]\)\+\n} 3 } } */
/* { dg-final { scan-assembler "moveq #4,d0" } } */
/* { dg-final { scan-assembler "moveq #22,d0" } } */
/* { dg-final { scan-assembler "moveq #-1,d0" } } */
/* { dg-final { scan-assembler "move.w #32767,d0" } } */
/* { dg-final { scan-assembler-times "dbra" 4 } } */
/* { dg-final { scan-assembler-not "_memcpy" } } */
