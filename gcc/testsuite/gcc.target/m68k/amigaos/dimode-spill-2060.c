/* -m68020-60 code runs on the 68020 and 68030 too, where a memory operand
   costs much more than a register one, so LRA still inherits a spilled
   64-bit value into registers there, even for an insn that reads only one
   of its words (see dimode-spill-040.c).  */

/* { dg-do compile } */
/* { dg-options "-m68020-60 -O2 -fomit-frame-pointer -fdump-rtl-reload" } */

typedef unsigned long long u64;

#define ROTR(x, s) (((x) >> s) | (x) << (64 - s))
#define Sigma0(x) (ROTR ((x), 28) ^ ROTR ((x), 34) ^ ROTR ((x), 39))
#define Sigma1(x) (ROTR ((x), 14) ^ ROTR ((x), 18) ^ ROTR ((x), 41))
#define Ch(x, y, z) (((x) & (y)) ^ ((~(x)) & (z)))
#define Maj(x, y, z) (((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)))
#define ROUND(i, a, b, c, d, e, f, g, h)			\
  do {								\
    T1 = X[i] = W[i];						\
    T1 += h + Sigma1 (e) + Ch (e, f, g) + K512[i];		\
    h = Sigma0 (a) + Maj (a, b, c);				\
    d += T1;							\
    h += T1;							\
  } while (0)

extern const u64 K512[80];
extern u64 ctx[8], W[16], X[16];

void
block (void)
{
  u64 a = ctx[0], b = ctx[1], c = ctx[2], d = ctx[3];
  u64 e = ctx[4], f = ctx[5], g = ctx[6], h = ctx[7], T1;

  ROUND (0, a, b, c, d, e, f, g, h);
  ROUND (1, h, a, b, c, d, e, f, g);
  ROUND (2, g, h, a, b, c, d, e, f);
  ROUND (3, f, g, h, a, b, c, d, e);

  ctx[0] += a; ctx[1] += b; ctx[2] += c; ctx[3] += d;
  ctx[4] += e; ctx[5] += f; ctx[6] += g; ctx[7] += h;
}

/* { dg-final { scan-rtl-dump-not "because only some of its words are used" "reload" } } */
/* The spilled 64-bit values are still inherited into registers.  */
/* { dg-final { scan-rtl-dump {Inheritance reuse change [0-9]+->[0-9]+ \(bb[0-9]+\):\n[^\n]*:DI} "reload" } } */
