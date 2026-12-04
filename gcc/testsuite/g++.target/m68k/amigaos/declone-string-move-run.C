/* Moving a std::string at -Os, which implies -fdeclone-ctor-dtor, must
   link.  Without aliases, the move constructor called a unified C4
   constructor that libstdc++'s explicit instantiation does not export
   (PR c++/125359); with them, the complete and base constructors are
   aliases of one function.  */
/* { dg-do run } */
/* { dg-options "-Os -std=gnu++20" } */

#include <string>
#include <utility>

std::string g;

__attribute__ ((noinline)) void
take (std::string s)
{
  g = s;
}

int
main ()
{
  std::string a ("long enough to live on the heap");
  take (std::move (a));
  return g.size () != 31;
}
