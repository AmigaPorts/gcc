/* { dg-do compile } */
/* { dg-skip-if "arguments are in registers" { *-*-* } { "-mregparm*" "-msasregparm" } } */
/* { dg-options "-O2 -m68000 -mpcrel" } */

/* The address of SUB has to be loaded into a0 or a1 for the jump, so its
   arguments must not take both.  */

int r;

static int __attribute__ ((noinline, noclone))
sub (int *p, int *q)
{
  r++;
  return *p - *q;
}

int
rsub (int *p, int *q)
{
  __attribute__ ((musttail)) return sub (q, p);
}

int
sub1 (int *p, int *q)
{
  return sub (p, q) + 1;
}

/* { dg-final { scan-assembler {jmp \(%?a[01]\)} } } */
