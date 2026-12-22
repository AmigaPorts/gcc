/* va_getlinearva passes the va_list itself to __builtin_getlinearva,
   which takes a __va_list_tag *, and gives the type it was asked for.  */
/* { dg-do compile } */
/* { dg-options "-O2 -Wall -Wextra" } */

#include <stdarg.h>

long * __attribute__((linearvarargs))
f (int n, ...)
{
  va_list args;
  long *stack;

  va_startlinear (args, n);
  stack = va_getlinearva (args, long *);
  va_end (args);
  return stack;
}
