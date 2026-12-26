// On AmigaOS 4, <cstdlib> should expose std::strtold for both newlib
// and clib4.  Keep the clib2 runtime variants on their existing API.
// { dg-do link }

#include <cstdlib>

int
main ()
{
#ifndef __CLIB2__
  return std::strtold ("1.5", 0) != 1.5L;
#else
  return 0;
#endif
}
