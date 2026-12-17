/* { dg-do compile } */
/* { dg-skip-if "the 68000 calls through a register there" { *-*-* } { "-fbaserel*" "-resident*" "-mpcrel" } } */
/* { dg-options "-O2 -m68000 -msoft-float -fomit-frame-pointer" } */
/* gcc passes the arguments of the soft-float arithmetic in registers: floats
   in d0 and d1, doubles in d0/d1 and d2/d3.  The result is where the next
   operation takes its first argument.  */

#define ARITHMETIC(NAME, TYPE) \
  TYPE NAME##_add (TYPE a, TYPE b) { return a + b; } \
  TYPE NAME##_sub (TYPE a, TYPE b) { return a - b; } \
  TYPE NAME##_mul (TYPE a, TYPE b) { return a * b; } \
  TYPE NAME##_div (TYPE a, TYPE b) { return a / b; }

ARITHMETIC (f, float)
ARITHMETIC (d, double)

float f_chain (float a, float b, float c) { return a * b + c; }

/* { dg-final { scan-assembler-times {jsr "_d0d1@__addsf3"} 2 } } */
/* { dg-final { scan-assembler-times {jsr "_d0d1@__subsf3"} 1 } } */
/* { dg-final { scan-assembler-times {jsr "_d0d1@__mulsf3"} 2 } } */
/* { dg-final { scan-assembler-times {jsr "_d0d1@__divsf3"} 1 } } */
/* { dg-final { scan-assembler-times {jsr "_d0d2@__adddf3"} 1 } } */
/* { dg-final { scan-assembler-times {jsr "_d0d2@__subdf3"} 1 } } */
/* { dg-final { scan-assembler-times {jsr "_d0d2@__muldf3"} 1 } } */
/* { dg-final { scan-assembler-times {jsr "_d0d2@__divdf3"} 1 } } */
/* { dg-final { scan-assembler {jsr "_d0d1@__mulsf3"\n\tmove\.l 12\(sp\),d1\n\tjsr "_d0d1@__addsf3"} } } */
