/* { dg-do compile { target powerpc-*-morphos* } } */
/* { dg-options "-O2 -mbaserel32" } */

int counter;
int __saveds
increment (void)
{
  return ++counter;
}

/* { dg-final { scan-assembler "stw 13," } } */
/* { dg-final { scan-assembler "bl __restore_r13" } } */
/* { dg-final { scan-assembler "counter@drel@ha" } } */
/* { dg-final { scan-assembler "counter@drel@l" } } */
/* { dg-final { scan-assembler "lwz 13," } } */
