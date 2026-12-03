/* -O2 runs regrename from the 68020 on, which removes the copies LRA
   leaves after two-address instructions with a reloaded input.  */
/* { dg-do compile } */
/* { dg-options "-O2 -m68020 -fdump-rtl-rnreg" } */
/* { dg-final { scan-rtl-dump "Creating chain" "rnreg" } } */

int
f (int a, int b)
{
  return (a << 3) ^ (b >> 2) ^ a;
}
