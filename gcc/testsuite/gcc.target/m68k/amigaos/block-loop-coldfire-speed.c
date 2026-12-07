/* { dg-do compile } */
/* { dg-options "-O2 -mcpu=5475" } */
/* ColdFire has no dbra.  The block expanders emitted their loops with it
   anyway, and the insn was not recognized.  They count down a long
   with subq.l and jcc instead.  */

struct block256 { long v[64]; };

void
copy256 (struct block256 *d, const struct block256 *s)
{
  *d = *s;
}

void
clear256 (struct block256 *d)
{
  __builtin_memset (d, 0, sizeof *d);
}

/* { dg-final { scan-assembler-not "dbra" } } */
/* { dg-final { scan-assembler-not "_memcpy" } } */
/* { dg-final { scan-assembler-not "_memset" } } */
/* { dg-final { scan-assembler-times {subq\.l #1,d[0-7]\n\tjcc } 2 } } */
