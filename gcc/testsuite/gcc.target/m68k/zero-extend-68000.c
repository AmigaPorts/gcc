/* On the 68000 a word is extended in place faster with swap and clr.w than
   with and.l #65535.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -m68000" } */

unsigned long
in_place (unsigned long x)
{
  return (x >> 3) & 0xffff;
}

/* { dg-final { scan-assembler-not {and\.l #65535} } } */
/* { dg-final { scan-assembler-times {swap} 2 } } */
