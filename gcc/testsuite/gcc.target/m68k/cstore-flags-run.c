/* { dg-do run } */
/* { dg-options "-O2" } */

/* The result of the comparison can get the register of the value that it
   compares.  The branch on the result must not use the flags of the old
   value.  */

/* The flags come from a tst.b for the comparison.  */

__attribute__ ((noipa)) int
after_tst (signed char a, signed char b, signed char *p)
{
  a += b;
  a = -(a > 0);
  *p &= a;
  return a;
}

/* They come from the and.b in front of it.  */

__attribute__ ((noipa)) int
after_and (int a, int b, signed char *p)
{
  signed char c = a & b;
  c = -(c > 0);
  *p &= c;
  return c;
}

int
main (void)
{
  signed char c = 1;
  after_tst (-5, 0, &c);
  if (c != 0)
    __builtin_abort ();
  c = 1;
  after_tst (5, 0, &c);
  if (c != 1)
    __builtin_abort ();
  after_and (-5, -1, &c);
  if (c != 0)
    __builtin_abort ();
  c = 1;
  after_and (5, -1, &c);
  if (c != 1)
    __builtin_abort ();
  return 0;
}
