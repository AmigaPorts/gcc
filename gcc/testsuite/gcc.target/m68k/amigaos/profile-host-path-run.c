/* { dg-do run } */
/* { dg-options "-O2 -fprofile-generate" } */
/* { dg-skip-if "no unsetenv in nix13" { *-*-* } { "-mcrt=nix13" } { "" } } */

/* libgcov on AmigaOS without GCOV_PREFIX.  The data file name is the
   object's path on the build host, "/home/.../<name>.gcda", and on AmigaOS
   "/home" names a directory in the parent of the current directory.  The
   whole host path goes below the current directory instead, so that two
   objects with the same file name in different directories stay apart: the
   file must be found there, below at least one directory.  */

#include <stdlib.h>
#include "profile-find.h"

extern void __gcov_dump (void);

int
main (void)
{
  char path[512];

  unsetenv ("GCOV_PREFIX");
  unsetenv ("GCOV_PREFIX_STRIP");
  __gcov_dump ();

  if (!profile_find ("", "profile-host-path-run", path, sizeof path, 0))
    {
      printf ("FAIL: no data file below the current directory\n");
      return 1;
    }
  if (strchr (path, '/') == NULL)
    {
      printf ("FAIL: %s is not below a directory\n", path);
      profile_remove (path, "");
      return 1;
    }
  profile_remove (path, "");
  return 0;
}
