/* { dg-do run } */

/* A long long must not take a register that is in use: a1, which has the
   address of a structure result, or one that __asm gives to another argument.
   regparm-struct-pair.c checks the registers.  */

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

__attribute__ ((noipa, regparm (4))) int
explicit_register (register int x __asm ("d1"), long long y)
{
  return x - y;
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
  if (explicit_register (9, 0x300000004) != 5)
    __builtin_abort ();
  return 0;
}
