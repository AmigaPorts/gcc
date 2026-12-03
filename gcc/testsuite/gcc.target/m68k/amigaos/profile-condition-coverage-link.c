/* { dg-do link } */
/* { dg-options "-fcondition-coverage" } */

/* -fcondition-coverage needs libgcov like -fprofile-arcs; the AmigaOS LIB_SPEC
   did not link it, so __gcov_init was undefined.  */

int
f (int a, int b)
{
  return a && b;
}

int
main (void)
{
  return f (1, 0);
}
