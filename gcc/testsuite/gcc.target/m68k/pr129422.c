/* PR rtl-optimization/129422 */
/* { dg-do run } */
/* { dg-options "-Os" } */

/* J is an operand of the multiplication and in the address of the store, and
   dies there.  The product must not get the register of J, because the store
   comes after it.  */

#define NI __attribute__ ((noipa))

/* A store to the wrong address still hits this array.  */
static long a[400];

NI void
constant (char *p, long j)
{
  j &= 124;
  *(long *) (p + j) = j * 100;
}

NI void
square (char *p, long j)
{
  j &= 124;
  *(long *) (p + j) = j * j;
}

NI void
product (char *p, long j, short k)
{
  j &= 124;
  *(long *) (p + j) = j * k;
}

NI void
check (long want)
{
  for (int i = 0; i < 400; i++)
    if (a[i] != (i == 3 ? want : 0))
      __builtin_abort ();
  a[3] = 0;
}

int
main (void)
{
  constant ((char *) a, 12);
  check (1200);
  square ((char *) a, 12);
  check (144);
  product ((char *) a, 12, 7);
  check (84);
  return 0;
}
