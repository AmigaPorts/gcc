/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer" } */
/* { dg-skip-if "arguments are in registers" { *-*-* } { "-mregparm*" "-msasregparm" "-mno-local-regparm" } } */

/* Only this file calls ADD, so its arguments are in registers.  */

int x, y;

static int __attribute__ ((noinline))
add (int a, int b)
{
  x = b;
  return a * 3 + b;
}

int
call_add (void)
{
  return add (x, y) + add (y, x);
}

/* { dg-final { scan-assembler-not {\s_?[xy],-\(%?sp\)} } } */
/* { dg-final { scan-assembler-not {[0-9]\(%?sp\)|\([0-9]+,%?sp\)} } } */
