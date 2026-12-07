/* A mask that moveq does not load, as 255, was taken in a register
   only: moveq #0,d0; not.b d0.  Where no register is free that took one
   from another value.  When optimizing for speed it is an immediate
   now, except for the 68020 and 68030.  */
/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer" } */
/* { dg-final { scan-assembler-times {and\.l #255,d[0-7]} 3 } } */

void use (int, int, int, int, int, int);

int
k (int a, int b, int c, int d, int e, int f, int g)
{
  use (a, b, c, d, e, f);
  a &= 255;
  b &= 255;
  c &= 255;
  use (a, b, c, d, e, f);
  return (a & 255) + (g & 200);
}
