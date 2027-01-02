/* { dg-do compile } */
/* { dg-options "-O2 -w" } */

/* ACC is 0 where it isn't initialized, so the comparison is A >= 0.  That was an
   internal compiler error.  */

struct s { unsigned short b; };
volatile unsigned int vol;

struct s
f (unsigned int a)
{
  unsigned int acc;
  if (vol)
    acc += acc;
  struct s r;
  r.b = a >= acc;
  return r;
}
