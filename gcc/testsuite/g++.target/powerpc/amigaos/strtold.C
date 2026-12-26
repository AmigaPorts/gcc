// Both newlib and clib4 provide strtold.  The clib2 SDK declares it
// without providing the symbol, so <cstdlib> must still work without it.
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
