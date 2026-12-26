/* libnix uses the BSD typedef guards in <machine/ansi.h> before
   requesting individual types from <stddef.h>.  */
/* { dg-do compile { target powerpc-*-morphos* } } */
/* { dg-options "-noixemul" } */

/* The ixemul version of setjmp.h rejects a libnix translation unit.  */
#include <setjmp.h>
#include <sys/time.h>
#include <stdlib.h>
#include <string.h>

size_t
width (const wchar_t *s)
{
  return sizeof (*s);
}
