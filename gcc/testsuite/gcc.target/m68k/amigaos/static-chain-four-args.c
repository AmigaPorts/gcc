/* { dg-do compile } */
/* { dg-options "-O2 -m68020 -mregparm=2 -fomit-frame-pointer -ffixed-a2" } */
/* With arguments in d0, d1, a0 and a1, only registers that calls preserve are
   left for the static chain.  A direct call can use them, here a3 as a2 is
   fixed, but a trampoline can't.  */

extern void use (void *);

long
direct (char *p, long k)
{
  __attribute__ ((noipa)) long
  nested (char *q, char *r, long a, long b)
  {
    return *q + *r + a + b + k;
  }
  return nested (p, p, 1, 2) + 1;
}

void
address (long k)
{
  long
  nested (char *q, char *r, long a, long b)	/* { dg-error "cannot take the address of nested function" } */
  {
    return *q + *r + a + b + k;
  }
  use (nested);
}
