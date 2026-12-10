/* A function with the stkparm or regparm attribute loses an unused
   parameter, as a function without it does.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fdump-ipa-sra" } */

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

/* { dg-final { scan-ipa-dump-times "Will remove parameter 0" 2 "sra" } } */
