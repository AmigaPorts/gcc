/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer -ffixed-a0" } */
/* { dg-skip-if "arguments are in registers" { *-*-* } { "-mregparm*" "-msasregparm" } } */

/* Something else owns a0, so ADD takes its arguments on the stack.  */

int x, *y;

static int __attribute__ ((noinline))
add (int a, int *b)
{
  x = a;
  return a * 3 + *b;
}

int
call_add (void)
{
  return add (x, y) + add (1, y);
}

/* { dg-final { scan-assembler {move\.[lw] _?x,-\(%?sp\)} } } */
/* { dg-final { scan-assembler-not {%?a0} } } */
