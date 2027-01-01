/* { dg-do run } */
/* { dg-options "-O2" } */

/* The structure is allocated with the size of its first version, which has no
   ADDED.  Loading that although VERSION is 1 reads behind the allocation;
   volamos --sanitize reports that.  */

#include <exec/types.h>
#include <exec/memory.h>
#include <proto/exec.h>

struct info_v1 { long count, version; };
struct info { long count, version, added; };

long __attribute__ ((noinline, noclone))
sum (struct info *info, char *p, int n)
{
  long s = 0;
  do
    {
      s += info->count;
      if (*p++ && info->version >= 2)
	s += info->added;
      info->count++;
    }
  while (--n);
  return s;
}

char flags[3] = { 1, 0, 1 };

int
main (void)
{
  struct info_v1 *info = AllocMem (sizeof (*info), MEMF_ANY);
  if (!info)
    return 0;
  info->count = 1;
  info->version = 1;
  long s = sum ((struct info *) info, flags, 3);
  FreeMem (info, sizeof (*info));

  struct info *full = AllocMem (sizeof (*full), MEMF_ANY);
  if (!full)
    return 0;
  full->count = 1;
  full->version = 2;
  full->added = 100;
  long t = sum (full, flags, 3);
  FreeMem (full, sizeof (*full));

  if (s != 1 + 2 + 3 || t != 1 + 2 + 3 + 200)
    __builtin_abort ();
  return 0;
}
