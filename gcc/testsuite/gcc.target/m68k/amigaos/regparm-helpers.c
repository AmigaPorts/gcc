/* { dg-do compile } */
/* { dg-skip-if "the 68000 calls through a register there" { *-*-* } { "-fbaserel*" "-resident*" "-mpcrel" } } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer" } */
/* The arguments of the integer helpers go in registers: nothing is pushed.
   A remainder on its own takes it from the 32-bit divide helper, rather
   than from a 64-bit one.  */

long mul (long a, long b) { return a * b; }
long divide (long a, long b) { return a / b; }
long modulo (long a, long b) { return a % b; }
unsigned long udivide (unsigned long a, unsigned long b) { return a / b; }
unsigned long umodulo (unsigned long a, unsigned long b) { return a % b; }
long long divide64 (long long a, long long b) { return a / b; }
long long modulo64 (long long a, long long b) { return a % b; }
unsigned long long
udivide64 (unsigned long long a, unsigned long long b)
{
  return a / b;
}
unsigned long long
umodulo64 (unsigned long long a, unsigned long long b)
{
  return a % b;
}

/* { dg-final { scan-assembler-not {-\(sp\)} } } */
/* { dg-final { scan-assembler-times {jsr "@__mulsi3"} 1 } } */
/* { dg-final { scan-assembler-times {jsr "@__divmodsi4"} 2 } } */
/* { dg-final { scan-assembler-times {jsr "@__udivmodsi4"} 2 } } */
/* { dg-final { scan-assembler-times {jsr "_d0a0@__divdi3"} 1 } } */
/* { dg-final { scan-assembler-times {jsr "_d0a0@__moddi3"} 1 } } */
/* { dg-final { scan-assembler-times {jsr "_d0a0@__udivdi3"} 1 } } */
/* { dg-final { scan-assembler-times {jsr "_d0a0@__umoddi3"} 1 } } */
