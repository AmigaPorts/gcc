/* { dg-do link { target powerpc-*-morphos* } } */
/* { dg-options "-mclib=newlib -mbaserel32" } */

/* The base-relative ixemul libc in lib/libb32 must not shadow Newlib.  */
#include <newlib.h>
#include <stdlib.h>
#include <reent.h>

int
main (void)
{
  return _strtol_r (_REENT, "0", NULL, 10);
}
