/* { dg-do compile } */
/* { dg-skip-if "the 68000 calls through a register there" { *-*-* } { "-fbaserel*" "-resident*" "-mpcrel" } } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer" } */
/* The argument of libgcc's bit counts goes in d0, or d0/d1: nothing is
   pushed.  */

int clz (unsigned long x) { return __builtin_clzl (x); }
int ctz (unsigned long x) { return __builtin_ctzl (x); }
int first (unsigned long x) { return __builtin_ffsl (x); }
int clrsb (long x) { return __builtin_clrsbl (x); }
int popcount (unsigned long x) { return __builtin_popcountl (x); }
int parity (unsigned long x) { return __builtin_parityl (x); }
int clzll (unsigned long long x) { return __builtin_clzll (x); }
int ctzll (unsigned long long x) { return __builtin_ctzll (x); }
int firstll (unsigned long long x) { return __builtin_ffsll (x); }
int clrsbll (long long x) { return __builtin_clrsbll (x); }
int popcountll (unsigned long long x) { return __builtin_popcountll (x); }
int parityll (unsigned long long x) { return __builtin_parityll (x); }

/* { dg-final { scan-assembler-not {-\(sp\)} } } */
/* { dg-final { scan-assembler-times {j(sr|ra|mp) "@__clzsi2"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra|mp) "@__ctzsi2"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra|mp) "@__ffssi2"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra|mp) "@__clrsbsi2"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra|mp) "@__popcountsi2"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra|mp) "@__paritysi2"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra|mp) "_d0@__clzdi2"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra|mp) "_d0@__ctzdi2"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra|mp) "_d0@__ffsdi2"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra|mp) "_d0@__clrsbdi2"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra|mp) "_d0@__popcountdi2"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra|mp) "_d0@__paritydi2"} 1 } } */
