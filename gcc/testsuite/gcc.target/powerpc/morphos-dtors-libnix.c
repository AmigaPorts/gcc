/* { dg-do link { target powerpc-*-morphos* } } */
/* { dg-options "-O2 -mclib=libnix" } */

#include "morphos-dtors.c"

/* { dg-final { scan-symbol "00000000.d.__DTOR_LIST__" } } */
/* { dg-final { scan-symbol "0000000c.D.__DTOR_END__" } } */
