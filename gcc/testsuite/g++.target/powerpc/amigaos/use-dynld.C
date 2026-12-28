// Both the application and libstdc++.so need local save/restore helpers.
// { dg-do link }
// { dg-options "-std=c++17 -Os -use-dynld" }

#include <filesystem>
#include <iostream>

int
main ()
{
  try
    {
      std::cout << std::filesystem::current_path ();
    }
  catch (const std::filesystem::filesystem_error& e)
    {
      std::cerr << e.what ();
      return 1;
    }
}
