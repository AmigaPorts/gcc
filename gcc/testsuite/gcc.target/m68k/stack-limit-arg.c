/* { dg-do compile { target m68k*-*-uclinux* } } */
/* { dg-options "-O2 -m68020 -fomit-frame-pointer -fstack-limit-symbol=limit" } */
/* { dg-skip-if "arguments are in registers" { *-*-* } { "-mregparm*" "-msasregparm" } } */

/* The prologue loads the stack limit into d0 where the offset to a symbol is
   not a valid constant, so ADD must not take an argument there.  */

static int __attribute__ ((noinline))
add (int a, int b)
{
  return a * 3 + b;
}

int
call_add (int a, int b)
{
  return add (a, b) + add (b, a);
}

/* { dg-final { scan-assembler {#limit[^\n]*,%d0} } } */
/* { dg-final { scan-assembler-times {move\.l [^\n]*,-\(%sp\)|pea } 4 } } */
