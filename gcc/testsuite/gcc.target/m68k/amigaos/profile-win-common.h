/* The data file of a test compiled with -fprofile-generate=<Windows
   directory>: the name libgcov sees is that directory, a separator and the
   object's mangled path, as when the compiler runs on Windows.  */

#include <stdlib.h>
#include "profile-find.h"

extern void __gcov_dump (void);
extern void __gcov_reset (void);

static int failures;

/* Is a data file of STEM directly in DIR, not below it?  */

static int
profile_in (const char *dir, const char *stem, char *out, size_t size)
{
  struct dirent *e;
  DIR *d = opendir (dir);
  int found = 0;

  if (d == NULL)
    return 0;
  while (!found && (e = readdir (d)) != NULL)
    {
      size_t l = strlen (e->d_name);
      if (l > 5 && strcmp (e->d_name + l - 5, ".gcda") == 0
	  && strstr (e->d_name, stem) != NULL)
	{
	  profile_join (out, size, dir, e->d_name);
	  found = 1;
	}
    }
  closedir (d);
  return found;
}

/* Run in HOME, an empty directory of its own.  Without GCOV_PREFIX the file
   must be in HOME/EXPECT.  With GCOV_PREFIX PREFIX and a GCOV_PREFIX_STRIP
   that removes every directory, it must be in PREFIX itself.  */

static int
profile_win_check (const char *home, const char *expect, const char *prefix,
		   const char *stem)
{
  char path[512];

  mkdir (home, 0777);
  if (chdir (home) != 0)
    {
      printf ("FAIL: chdir %s\n", home);
      return 1;
    }
  unsetenv ("GCOV_PREFIX");
  unsetenv ("GCOV_PREFIX_STRIP");
  __gcov_dump ();
  if (profile_in (expect, stem, path, sizeof path))
    profile_remove (path, "");
  else
    {
      printf ("FAIL: no data file in %s/%s\n", home, expect);
      if (profile_find ("", stem, path, sizeof path, 0))
	{
	  printf ("  found %s instead\n", path);
	  profile_remove (path, "");
	}
      failures++;
    }

  mkdir (prefix, 0777);
  setenv ("GCOV_PREFIX", prefix, 1);
  setenv ("GCOV_PREFIX_STRIP", "1000", 1);
  __gcov_reset ();
  __gcov_dump ();
  if (profile_in (prefix, stem, path, sizeof path))
    remove (path);
  else
    {
      printf ("FAIL: GCOV_PREFIX_STRIP=1000: no data file in %s\n", prefix);
      if (profile_find (prefix, stem, path, sizeof path, 0))
	{
	  printf ("  found %s instead\n", path);
	  profile_remove (path, prefix);
	}
      failures++;
    }
  unsetenv ("GCOV_PREFIX");
  unsetenv ("GCOV_PREFIX_STRIP");
  rmdir (prefix);
  chdir ("T:");
  rmdir (home);
  return failures != 0;
}
