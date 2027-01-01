/* { dg-do run } */
/* { dg-options "-O2" } */

/* The address of the result is in a1, so a long long that finds no pair of data
   registers can't go in a1 and a2.  */

struct pair { unsigned char h, l; };

__attribute__ ((noipa, regparm (3))) struct pair
three_ints (int a, int b, int c, long long d)
{
  struct pair s = { a + b + c, d };
  return s;
}

__attribute__ ((noipa, regparm (3))) struct pair
two_long_longs (long long d, long long e)
{
  struct pair s = { d, e };
  return s;
}

/* d0 and then the pair d1 and d2, or a2 and a3.  */

__attribute__ ((noipa, regparm (4))) struct pair
four_registers (int a, long long d, long long e)
{
  struct pair s = { a + d, e };
  return s;
}

int
main (void)
{
  struct pair s = three_ints (1, 2, 3, 0x500000007);
  if (s.h != 6 || s.l != 7)
    __builtin_abort ();
  s = two_long_longs (0x300000004, 0x500000006);
  if (s.h != 4 || s.l != 6)
    __builtin_abort ();
  s = four_registers (1, 0x300000004, 0x500000006);
  if (s.h != 5 || s.l != 6)
    __builtin_abort ();
  return 0;
}
