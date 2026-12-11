/* The clone that loses an unused parameter keeps the calling convention:
   with -mregparm=2, the stkparm function still takes its argument on the
   stack, and the regparm (2) one in d0.  */
/* { dg-do compile } */
/* { dg-skip-if "the board passes arguments in registers" { *-*-* } { "-mregparm*" "-msasregparm" } { "" } } */
/* { dg-options "-O2 -mregparm=2 -fomit-frame-pointer" } */

extern int sink;

static int __attribute__ ((noinline, stkparm))
stack_args (int unused, int x)
{
  return x * 3 + sink;
}

static int __attribute__ ((noinline, regparm (2)))
register_args (int unused, int x)
{
  return x * 5 + sink;
}

int
caller (int x)
{
  return stack_args (0, x) + stack_args (1, x + 1)
	 + register_args (2, x) + register_args (3, x + 1);
}

/* { dg-final { scan-assembler {_stack_args\.isra\.0:\n\t[^\n]*4\(sp\),} } } */
/* { dg-final { scan-assembler {\(sp\)\n\tjsr \(?_stack_args\.isra\.0} } } */
/* { dg-final { scan-assembler {_register_args\.isra\.0:\n\t[a-z.]+ d0,} } } */
