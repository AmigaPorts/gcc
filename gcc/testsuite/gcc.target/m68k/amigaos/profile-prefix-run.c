/* { dg-do run } */
/* { dg-options "-O2 -fprofile-generate" } */
/* { dg-skip-if "no setenv or mkdir in nix13" { *-*-* } { "-mcrt=nix13" } { "" } } */

/* libgcov on AmigaOS.  With GCOV_PREFIX_STRIP, only the data file name:
   - GCOV_PREFIX "T:": the file is T:<name>.gcda.  "T:/<name>.gcda" would
     name the parent of T:.
   - GCOV_PREFIX "T:gcc-gcov-prefix/sub": both directories are made.
   Without GCOV_PREFIX_STRIP:
   - GCOV_PREFIX "T:gcc-gcov-prefix/": the build host's path follows the
     prefix with one separator, not two, as a hierarchy below it.  */

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "profile-find.h"

#define DIR1 "T:gcc-gcov-prefix"
#define DIR2 DIR1 "/sub"

extern void __gcov_dump (void);
extern void __gcov_reset (void);

static int failures;

/* Remove the .gcda files of this test in DIR, return how many there were.  */

static int
remove_gcda (const char *dir)
{
  char name[256];
  DIR *d = opendir (dir);
  struct dirent *e;
  int n = 0;

  if (!d)
    return -1;
  while ((e = readdir (d)) != NULL)
    {
      size_t l = strlen (e->d_name);
      if (l > 5 && strcmp (e->d_name + l - 5, ".gcda") == 0
	  && strstr (e->d_name, "profile-prefix-run") != NULL)
	{
	  snprintf (name, sizeof name, "%s%s%s", dir,
		    dir[strlen (dir) - 1] == ':' ? "" : "/", e->d_name);
	  if (remove (name) == 0)
	    n++;
	}
    }
  closedir (d);
  return n;
}

static void
dump_to (const char *prefix)
{
  int n;

  setenv ("GCOV_PREFIX", prefix, 1);
  __gcov_dump ();
  n = remove_gcda (prefix);
  if (n != 1)
    {
      printf ("FAIL: %d data files in %s\n", n, prefix);
      failures++;
    }
}

int
main (void)
{
  setenv ("GCOV_PREFIX_STRIP", "1000", 1);
  dump_to ("T:");
  /* Dump again; the exit does not dump after the second one.  */
  __gcov_reset ();
  dump_to (DIR2);
  rmdir (DIR2);

  {
    char path[512];

    unsetenv ("GCOV_PREFIX_STRIP");
    setenv ("GCOV_PREFIX", DIR1 "/", 1);
    __gcov_reset ();
    __gcov_dump ();
    if (!profile_find (DIR1, "profile-prefix-run", path, sizeof path, 0))
      {
	printf ("FAIL: no data file below " DIR1 "\n");
	failures++;
      }
    else
      {
	if (strncmp (path, DIR1 "/", sizeof DIR1) != 0
	    || strstr (path, "//") != NULL)
	  {
	    printf ("FAIL: %s\n", path);
	    failures++;
	  }
	profile_remove (path, DIR1);
      }
  }
  rmdir (DIR1);
  /* libnix's setenv () sets a local variable of the calling shell.  */
  unsetenv ("GCOV_PREFIX");
  unsetenv ("GCOV_PREFIX_STRIP");
  return failures != 0;
}
