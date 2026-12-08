/* -Oz asks for the smallest code, and gets the loop with one move:
   moveq, one move and dbra, 8 bytes.  The two moves of -Os are faster and
   2 to 4 bytes more, because one move can stay behind the loop.  */
/* { dg-do compile } */
/* { dg-options "-Oz -m68000 -fomit-frame-pointer" } */

struct block44 { long v[11]; };
struct block47 { char v[47]; };

void
copy44 (struct block44 *d, const struct block44 *s)
{
  *d = *s;
}

void
copy47 (struct block47 *d, const struct block47 *s)
{
  *d = *s;
}

/* { dg-final { scan-assembler-times {move\.l \(a[01]\)\+,\(a[01]\)\+\n} 1 } } */
/* { dg-final { scan-assembler-times {move\.b \(a[01]\)\+,\(a[01]\)\+\n} 1 } } */
/* { dg-final { scan-assembler "moveq #10,d0" } } */
/* { dg-final { scan-assembler "moveq #46,d0" } } */
/* { dg-final { scan-assembler-times "dbra" 2 } } */
/* { dg-final { scan-assembler-not "_memcpy" } } */
