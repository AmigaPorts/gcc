/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer" } */
/* { dg-skip-if "arguments are in registers" { *-*-* } { "-mregparm*" "-msasregparm" } } */

/* An explicit regparm (0) keeps the arguments of a local function on the
   stack.  */

int x, y;

static int __attribute__ ((noinline, regparm (0)))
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

/* { dg-final { scan-assembler-times {move\.[lw] _?[xy],-\(%?sp\)} 4 } } */
