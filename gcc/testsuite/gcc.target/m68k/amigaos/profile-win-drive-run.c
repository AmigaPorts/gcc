/* { dg-do run } */
/* { dg-options "-O2 -fprofile-generate=C:\\\\gcc-gcov-w\\\\" } */
/* { dg-skip-if "no setenv or mkdir in nix13" { *-*-* } { "-mcrt=nix13" } { "" } } */

/* libgcov on AmigaOS with a Windows path that has a drive letter.  The
   drive stays as a directory: C:\gcc-gcov-w\<name>.gcda becomes
   C/gcc-gcov-w/<name>.gcda below the current directory, so that the same
   path on another drive gives another file.  GCOV_PREFIX_STRIP counts the
   backslashes, and the drive, as separators.  */

#include "profile-win-common.h"

int
main (void)
{
  return profile_win_check ("T:gcc-gcov-wd", "C/gcc-gcov-w",
			    "T:gcc-gcov-wd2", "profile-win-drive-run");
}
