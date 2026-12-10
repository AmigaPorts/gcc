// An exception thrown through the kept copy of a one-only function must be
// caught when ld discarded another copy with other code and other CFI:
// here the -O2 instantiations in libstdc++.a of std::vformat's internals,
// next to the -O0 ones of this file.
// { dg-do run { target c++20 } }
// { dg-options "-O0 -fexec-charset=ISO8859-1" }

#include <format>

int
main ()
{
  int i = 1;
  try
    {
      // Without Unicode, a fill character is a single byte.
      (void) std::vformat ("{:\xC4\x99<}", std::make_format_args (i));
    }
  catch (const std::format_error &)
    {
      return 0;
    }
  return 1;
}
