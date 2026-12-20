/* { dg-do compile } */
/* { dg-skip-if "the 68000 calls through a register there" { *-*-* } { "-fbaserel*" "-resident*" "-mpcrel" } } */
/* { dg-options "-O2 -m68000 -msoft-float -fomit-frame-pointer" } */
/* gcc passes the argument of the soft-float conversions of long long in d0,
   or d0/d1.  The result of one is where the next operation takes its first
   argument.  */

float ll_to_f (long long x) { return x; }
float ull_to_f (unsigned long long x) { return x; }
double ll_to_d (long long x) { return x; }
double ull_to_d (unsigned long long x) { return x; }
long long f_to_ll (float x) { return x; }
unsigned long long f_to_ull (float x) { return x; }
long long d_to_ll (double x) { return x; }
unsigned long long d_to_ull (double x) { return x; }

double chain (double x) { return (long long) x; }

/* { dg-final { scan-assembler-times {j(sr|ra) "_d0@__floatdisf"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) "_d0@__floatundisf"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) "_d0@__floatdidf"} 2 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) "_d0@__floatundidf"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) "_d0@__fixsfdi"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) "_d0@__fixunssfdi"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) "_d0@__fixdfdi"} 2 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) "_d0@__fixunsdfdi"} 1 } } */
/* { dg-final { scan-assembler {jsr "_d0@__fixdfdi"\n\tj(sr|ra) "_d0@__floatdidf"} } } */
/* { dg-final { scan-assembler-not {-\(sp\)} } } */
