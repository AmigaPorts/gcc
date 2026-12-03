/* Find the .gcda file of a test below a directory, at any depth, and remove
   it with the directories that lead to it.  "" is the current directory.  */

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

static void
profile_join (char *out, size_t size, const char *dir, const char *name)
{
  size_t l = strlen (dir);

  if (l == 0)
    snprintf (out, size, "%s", name);
  else if (dir[l - 1] == ':' || dir[l - 1] == '/')
    snprintf (out, size, "%s%s", dir, name);
  else
    snprintf (out, size, "%s/%s", dir, name);
}

/* The first file below DIR whose name contains STEM and ends in .gcda.  */

static int
profile_find (const char *dir, const char *stem, char *out, size_t size,
	      int depth)
{
  char path[512];
  struct dirent *e;
  struct stat st;
  DIR *d;
  int found = 0;

  if (depth > 40 || (d = opendir (dir)) == NULL)
    return 0;
  while (!found && (e = readdir (d)) != NULL)
    {
      size_t l = strlen (e->d_name);

      if (strcmp (e->d_name, ".") == 0 || strcmp (e->d_name, "..") == 0)
	continue;
      profile_join (path, sizeof path, dir, e->d_name);
      if (stat (path, &st) != 0)
	continue;
      if (S_ISDIR (st.st_mode))
	found = profile_find (path, stem, out, size, depth + 1);
      else if (l > 5 && strcmp (e->d_name + l - 5, ".gcda") == 0
	       && strstr (e->d_name, stem) != NULL)
	{
	  snprintf (out, size, "%s", path);
	  found = 1;
	}
    }
  closedir (d);
  return found;
}

/* Remove PATH, then each directory of it below BASE, which must be how
   PATH begins.  */

static void
profile_remove (const char *path, const char *base)
{
  char p[512];
  size_t keep = strlen (base);
  char *slash;

  snprintf (p, sizeof p, "%s", path);
  remove (p);
  while ((slash = strrchr (p, '/')) != NULL && (size_t) (slash - p) > keep)
    {
      *slash = '\0';
      rmdir (p);
    }
}
