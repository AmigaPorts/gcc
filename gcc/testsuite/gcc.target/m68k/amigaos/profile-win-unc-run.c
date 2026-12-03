/* { dg-do run } */
/* { dg-options "-O2 -fprofile-generate=\\\\\\\\srv\\\\share\\\\" } */
/* { dg-skip-if "no setenv or mkdir in nix13" { *-*-* } { "-mcrt=nix13" } { "" } } */

/* libgcov on AmigaOS with a Windows UNC path: \\srv\share\<name>.gcda
   becomes srv/share/<name>.gcda below the current directory, a directory
   for each component.  */

#include "profile-win-common.h"

int
main (void)
{
  return profile_win_check ("T:gcc-gcov-wu", "srv/share",
			    "T:gcc-gcov-wu2", "profile-win-unc-run");
}
