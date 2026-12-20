// va_getlinearva gives the type it was asked for, so C++ needs no cast.
// { dg-do compile }
// { dg-options "-O2 -Wall -Wextra" }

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
