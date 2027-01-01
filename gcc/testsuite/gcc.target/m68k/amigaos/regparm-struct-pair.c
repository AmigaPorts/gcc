/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -mmangle-regparm" } */

/* A register pair must not take a register that is in use: a1, which has the
   address of a structure result, or one that __asm gives to another argument.
   The names have the registers of the arguments, "s" for the stack.  */

struct pair { unsigned char h, l; };

__attribute__ ((noipa, regparm (3))) struct pair
three_ints (int a, int b, int c, long long d, int *p)
{
  struct pair s = { a + b + c, d + *p };
  return s;
}
/* { dg-final { scan-assembler "\n\"_d0d1d2sa0@three_ints\":" } } */

__attribute__ ((noipa, regparm (4))) struct pair
four_registers (int a, long long d, long long e)
{
  struct pair s = { a + d, e };
  return s;
}
/* { dg-final { scan-assembler "\n\"_d0d1a2@four_registers\":" } } */

__attribute__ ((noipa, regparm (4))) int
explicit_register (register int x __asm ("d1"), long long y)
{
  return x - y;
}
/* { dg-final { scan-assembler "\n\"_d1d2@explicit_register\":" } } */
