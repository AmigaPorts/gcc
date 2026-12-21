/* { dg-do compile } */
/* { dg-skip-if "the 68000 calls through a register there" { *-*-* } { "-fbaserel*" "-resident*" "-mpcrel" } } */
/* { dg-options "-O2 -m68000 -msoft-float -fomit-frame-pointer" } */
/* gcc passes the argument of the soft-float conversions in d0, or d0/d1.  The
   result of one is where the next operation takes its first argument.  */

float l_to_f (long x) { return x; }
float ul_to_f (unsigned long x) { return x; }
double l_to_d (long x) { return x; }
double ul_to_d (unsigned long x) { return x; }
long f_to_l (float x) { return x; }
unsigned long f_to_ul (float x) { return x; }
long d_to_l (double x) { return x; }
unsigned long d_to_ul (double x) { return x; }
double f_to_d (float x) { return x; }
float d_to_f (double x) { return x; }

/* Truncated to a long first: not one conversion from float to double.  */
double chain (float x) { return (long) x; }

/* { dg-final { scan-assembler-times {j(sr|ra) "@__floatsisf"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) "@__floatunsisf"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) "@__floatsidf"} 2 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) "@__floatunsidf"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) "_d0@__fixsfsi"} 2 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) "_d0@__fixunssfsi"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) "_d0@__fixdfsi"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) "_d0@__fixunsdfsi"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) "_d0@__extendsfdf2"} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) "_d0@__truncdfsf2"} 1 } } */
/* { dg-final { scan-assembler {jsr "_d0@__fixsfsi"\n\tj(sr|ra) "@__floatsidf"} } } */
