/* { dg-do run } */
/* { dg-additional-options "-std=gnu23 -mregparm" } */
/* A variadic function takes all its arguments on the stack, also without
   named ones.  */

#include <stdarg.h>

[[gnu::noipa]] static long
named (long a, ...)
{
  va_list ap;
  va_start (ap);
  long b = va_arg (ap, long);
  va_end (ap);
  return a * 10 + b;
}

[[gnu::noipa]] static long
unnamed (...)
{
  va_list ap;
  va_start (ap);
  long a = va_arg (ap, long), b = va_arg (ap, long);
  va_end (ap);
  return a * 10 + b;
}

__stdargs int
main (void)
{
  if (named (1L, 2L) != 12 || unnamed (3L, 4L) != 34)
    __builtin_abort ();
  return 0;
}
