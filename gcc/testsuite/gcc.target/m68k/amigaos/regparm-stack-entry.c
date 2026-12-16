/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer -msasregparm -mregparm-stack-entry" } */

/* -mregparm-stack-entry gives a public function that takes arguments in
   registers a second label, its plain name, for callers that pass them on
   the stack.  The code there loads the registers and falls through.  */

struct s12 { long a, b, c; };

/* In register order, one movem loads them; out of order, two moves.  */
long up (long a, long b, long *p, long *q) { return a - b + *p - *q; }
/* { dg-final { scan-assembler {\n_up:\n\tmovem.l 4\(sp\),d0/d1/a0/a1\n"@up":\n} } } */
long down (long *p, long a) { return a - *p; }
/* { dg-final { scan-assembler {\n_down:\n\tmove.l 4\(sp\),a0\n\tmove.l 8\(sp\),d0\n"@down":\n} } } */

/* An argument that stays on the stack moves down to where a register
   caller puts it.  */
long spill (long a, struct s12 s, long b) { return a - s.a + s.b - s.c + b; }
/* { dg-final { scan-assembler {\n_spill:\n\tmove.l 4\(sp\),d0\n\tmove.l 20\(sp\),d1\n\tmove.l 8\(sp\),4\(sp\)\n\tmove.l 12\(sp\),8\(sp\)\n\tmove.l 16\(sp\),12\(sp\)\n"@spill":\n} } } */

/* Both kinds of callers use a register that the declaration names.  */
long named (long a __asm ("d2")) { return a; }
/* { dg-final { scan-assembler {\n_named:\n"_d2@named":\n} } } */
long partly (long a, long b __asm ("a0"), long c) { return a + b - c; }
/* { dg-final { scan-assembler {\n_partly:\n\tmovem.l 4\(sp\),d0/d1\n"_d0a0d1@partly":\n} } } */

long __attribute__ ((weak)) weak (long a) { return a; }
/* { dg-final { scan-assembler {\t\.weak\t_weak\n} } } */

long alias (long a, long b, long *p, long *q) __attribute__ ((alias ("@up")));
/* { dg-final { scan-assembler {\t\.globl\t_alias\n\t\.set\t_alias,_up\n} } } */

/* Not with the same body merged into one function.  */
long up2 (long a, long b, long *p, long *q) { return a - b + *p - *q; }
/* { dg-final { scan-assembler {\n_up2:\n\tmovem} } } */

/* One entry: a local function, stack arguments, no arguments.  */
static __attribute__ ((noipa)) long local (long a) { return a; }
/* { dg-final { scan-assembler-not {\n_local:} } } */
long calls_local (void) { return local (1); }
__attribute__ ((stkparm)) long stk (long a) { return a; }
/* { dg-final { scan-assembler {\n_stk:} } } */
/* { dg-final { scan-assembler-not {"@stk"} } } */

/* Local, though its definition doesn't say so.  */
static long late_local (long a, long b);
long calls_late_local (long a) { return late_local (a, 2); }
__attribute__ ((noipa)) long late_local (long a, long b) { return a * b + 7; }
/* { dg-final { scan-assembler-not {\n_late_local:} } } */

/* Both names are weak, also without arguments.  */
long __attribute__ ((weak)) weak_noargs (void) { return 1; }
/* { dg-final { scan-assembler {\t\.weak\t_weak_noargs\n} } } */
/* { dg-final { scan-assembler {\t\.weak\t"@weak_noargs"\n} } } */

__interrupt void irq (long *p) { *p = 1; } /* { dg-warning "no stack entry for 'irq', an interrupt function" } */

__saveallregs void sar (long a) {} /* { dg-warning "no stack entry for 'sar', a 'saveallregs' function" } */
__saveallregs void sar_named (long a __asm ("d0")) {}

__attribute__ ((regparm (3))) long
three (long a, long b, long c) /* { dg-warning "no stack entry for 'three': it has an argument in 'd2'" } */
{
  return a + b - c;
}
