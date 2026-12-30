/* { dg-do compile } */
/* { dg-options "-O2" } */

/* A vector and a complex number that the loop changes are no pointers.  This
   was an internal compiler error with checking enabled.  */

typedef int v2si __attribute__ ((vector_size (8)));
typedef short v2hi __attribute__ ((vector_size (4)));

v2si
sum_v2si (v2si a, v2si *p, int n)
{
  do
    a += *p++;
  while (--n);
  return a;
}

v2hi
sum_v2hi (v2hi a, v2hi *p, int n)
{
  do
    a += *p++;
  while (--n);
  return a;
}

_Complex int
sum_complex (_Complex int a, _Complex int *p, int n)
{
  do
    a += *p++;
  while (--n);
  return a;
}
