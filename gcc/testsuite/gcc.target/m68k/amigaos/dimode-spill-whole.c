/* LRA still inherits a spilled 64-bit value into registers on the 68040
   for an insn that accesses all of its words, here through a DFmode
   subreg of the DImode value (see dimode-spill-040.c).  */

/* { dg-do compile } */
/* { dg-options "-m68040 -O2 -fomit-frame-pointer -fdump-rtl-reload" } */

typedef unsigned long long u64;
union u { u64 i; double d; };
extern u64 a[16];
extern double r[16];

void
f (int n)
{
  u64 x0 = a[0], x1 = a[1], x2 = a[2], x3 = a[3];
  u64 x4 = a[4], x5 = a[5], x6 = a[6], x7 = a[7];

  for (int k = 0; k < n; k++)
    {
      union u u0 = { x0 }, u1 = { x1 }, u2 = { x2 }, u3 = { x3 };
      union u u4 = { x4 }, u5 = { x5 }, u6 = { x6 }, u7 = { x7 };

      r[k & 15] = u0.d * u1.d + u2.d * u3.d + u4.d * u5.d + u6.d * u7.d;
      x0 += x1; x1 += x2; x2 += x3; x3 += x4;
      x4 += x5; x5 += x6; x6 += x7; x7 += x0;
      r[(k + 1) & 15] = u0.d + u7.d;
    }
}

/* A DImode value is inherited: the insn after a reuse line uses a DImode
   register.  */
/* { dg-final { scan-rtl-dump {Inheritance reuse change [0-9]+->[0-9]+ \(bb[0-9]+\):\n[^\n]*:DI} "reload" } } */
/* { dg-final { scan-rtl-dump-not "because only some of its words are used" "reload" } } */
