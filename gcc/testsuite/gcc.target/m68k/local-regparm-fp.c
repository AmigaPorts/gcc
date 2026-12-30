/* { dg-do compile } */
/* { dg-options "-Os -m68040 -mhard-float -fomit-frame-pointer" } */
/* { dg-skip-if "arguments are in registers" { *-*-* } { "-mregparm*" "-msasregparm" "-mno-local-regparm" } } */

/* Only this file calls ADD, so N is in a register.  A and B stay on the stack:
   fp0 and fp1 are the only FP registers that ADD need not save.  */

float x, y;
int i;

static void __attribute__ ((noinline))
add (float a, float b, int n)
{
  x = a + b;
  y = a - b;
  i = n;
}

void
call_add (void)
{
  add (x, y, i);
  add (y, x, 1);
}

/* { dg-final { scan-assembler-times {move\.l _?[xy],-\(%?sp\)} 4 } } */
/* { dg-final { scan-assembler-not {\s_?i,-\(%?sp\)} } } */
/* { dg-final { scan-assembler-not {fmovem} } } */
