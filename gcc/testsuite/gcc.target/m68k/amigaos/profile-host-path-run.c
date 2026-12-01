/* { dg-do run } */
/* { dg-options "-O2 -fprofile-generate" } */
/* { dg-skip-if "no unsetenv in nix13" { *-*-* } { "-mcrt=nix13" } { "" } } */

/* libgcov on AmigaOS without GCOV_PREFIX.  The data file name is the
   object's path on the build host, "/home/.../<name>.gcda", and on AmigaOS
   "/home" names a directory in the parent of the current directory.  The
   file goes to the current directory under its own name instead, and no
   directories are made.  */

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void __gcov_dump (void);

int
main (void)
{
  DIR *d;
  struct dirent *e;
  int n = 0;

  unsetenv ("GCOV_PREFIX");
  unsetenv ("GCOV_PREFIX_STRIP");
  __gcov_dump ();

  /* "" is the current directory.  */
  d = opendir ("");
  if (!d)
    {
      printf ("FAIL: opendir\n");
      return 1;
    }
  while ((e = readdir (d)) != NULL)
    {
      size_t l = strlen (e->d_name);
      if (l > 5 && strcmp (e->d_name + l - 5, ".gcda") == 0
	  && strstr (e->d_name, "profile-host-path-run") != NULL
	  && strchr (e->d_name, '/') == NULL)
	{
	  n++;
	  remove (e->d_name);
	}
    }
  closedir (d);
  if (n != 1)
    {
      printf ("FAIL: %d data files in the current directory\n", n);
      return 1;
    }
  return 0;
}
