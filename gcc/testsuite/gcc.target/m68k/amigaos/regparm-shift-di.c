/* { dg-do compile } */
/* { dg-skip-if "the 68000 calls through a register there" { *-*-* } { "-fbaserel*" "-resident*" "-mpcrel" } } */
/* { dg-options "-Os -m68000 -fomit-frame-pointer" } */
/* Optimizing for size, a 64-bit shift by a variable number of bits is a call
   to libgcc, with the number in a0: nothing is pushed.  */

long long shl (long long x, int n) { return x << n; }
long long sar (long long x, int n) { return x >> n; }
unsigned long long shr (unsigned long long x, int n) { return x >> n; }

/* { dg-final { scan-assembler-not {-\(sp\)} } } */
/* { dg-final { scan-assembler-times {j(sr|ra|mp) "_d0a0@__ashldi3"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra|mp) "_d0a0@__ashrdi3"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra|mp) "_d0a0@__lshrdi3"} 1 } } */
