/* drand48() in ixemul's prebuilt libc.a calls __muldi3 with its arguments on
   the stack, which libgcc has to define.  amigaos.exp runs this file with
   -mcrt=ixemul in place of the board's runtime.  */

/* { dg-do link } */

#include <stdlib.h>

int
main (void)
{
  return drand48 () < 1.0 ? 0 : 1;
}
