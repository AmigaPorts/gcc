/* A 64-bit value stored through a byte pointer is two longs from the
   68020 on.  The DImode MEM is only byte aligned; lower-subreg takes its
   halves, which simplify_subreg refused with STRICT_ALIGNMENT, and the
   compiler stopped in simplify_gen_subreg_concatn (libstdc++'s
   floating_from_chars.cc).  */
/* { dg-do compile } */
/* { dg-options "-m68020 -O2 -fomit-frame-pointer" } */

typedef unsigned long long u64;

void
store (char *p, u64 m, int e)
{
  u64 r = m | ((u64) e << 52);
  __builtin_memcpy (p, &r, 8);
}

u64
load (const char *p)
{
  u64 r;
  __builtin_memcpy (&r, p, 8);
  return r + 1;
}

/* { dg-final { scan-assembler-not "move\\.b" } } */
/* { dg-final { scan-assembler-not "memcpy" } } */
