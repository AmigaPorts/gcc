/* { dg-do compile { target powerpc-*-warpos* } } */
/* { dg-options "-O2 -mno-relocatable" } */

/* Object-only users can explicitly opt out of the default GOT.  */
extern int value;

int *
get_value (void)
{
  return &value;
}

/* { dg-final { scan-assembler "value@ha" } } */
