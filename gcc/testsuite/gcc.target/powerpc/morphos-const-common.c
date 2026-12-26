/* A tentative external definition needs a common symbol, even when
   its type is read-only.  Have the assembler validate the directive.  */
/* { dg-do assemble { target powerpc-*-morphos* } } */
/* { dg-options "-mbaserel32 -noixemul -fcommon" } */

const int x;
const long y[8] __attribute__ ((aligned (32)));
