/* { dg-do compile } */
/* { dg-options "-O2 -w" } */
/* The second file of local-regparm-lto.c.  */

register int *gp asm ("a0");
volatile int zero, s;

/* The register is only fixed once a function that uses it was compiled, so
   have one on both sides of GET.  */

void __attribute__ ((noinline, noclone))
before (void)
{
  s = *gp;
}

int __attribute__ ((noinline, noclone))
get (int *p, int n)
{
  if (zero)
    s = *gp;
  return *p + n;
}

void __attribute__ ((noinline, noclone))
after (void)
{
  s = *gp + 1;
}
