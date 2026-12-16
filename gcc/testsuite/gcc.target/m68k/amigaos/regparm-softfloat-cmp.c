/* { dg-do compile } */
/* { dg-skip-if "the 68000 calls through a register there" { *-*-* } { "-fbaserel*" "-resident*" "-mpcrel" } } */
/* { dg-options "-O2 -m68000 -msoft-float -fomit-frame-pointer" } */
/* gcc passes the arguments of the soft-float compares in registers, not on
   the stack.  For > and >=, it swaps the operands and calls the function for
   < and <=.  */

extern int hit;

#define COMPARES(NAME, TYPE) \
  void NAME##_eq (TYPE a, TYPE b) { if (a == b) hit = 1; } \
  void NAME##_ne (TYPE a, TYPE b) { if (a != b) hit = 1; } \
  void NAME##_lt (TYPE a, TYPE b) { if (a < b) hit = 1; } \
  void NAME##_le (TYPE a, TYPE b) { if (a <= b) hit = 1; } \
  void NAME##_gt (TYPE a, TYPE b) { if (a > b) hit = 1; } \
  void NAME##_ge (TYPE a, TYPE b) { if (a >= b) hit = 1; } \
  void NAME##_unordered (TYPE a, TYPE b) \
  { \
    if (__builtin_isunordered (a, b)) \
      hit = 1; \
  }

COMPARES (f, float)
COMPARES (d, double)

/* { dg-final { scan-assembler-not {-\(sp\)} } } */
/* { dg-final { scan-assembler-times {jsr "_d0d1@__eqsf2"} 2 } } */
/* { dg-final { scan-assembler-times {jsr "_d0d1@__lesf2"} 4 } } */
/* { dg-final { scan-assembler-times {jsr "_d0d1@__unordsf2"} 1 } } */
/* { dg-final { scan-assembler-times {jsr "_d0a0@__eqdf2"} 2 } } */
/* { dg-final { scan-assembler-times {jsr "_d0a0@__ledf2"} 4 } } */
/* { dg-final { scan-assembler-times {jsr "_d0a0@__unorddf2"} 1 } } */
