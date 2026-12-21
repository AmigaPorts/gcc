/* SPDX-License-Identifier: GPL-3.0-or-later
   Fixed-work libnix stdio driver.  The host checks every output byte.  */
#include <stdio.h>
#include <string.h>

static char buf[8192];

static int
copy (FILE *in, FILE *out, unsigned size)
{
  if (size == 1)
    {
      int c;
      while ((c = getc (in)) != EOF)
	if (putc (c, out) == EOF)
	  return 1;
    }
  else if (size == 0)
    {
      while (fgets (buf, sizeof buf, in))
	if (fputs (buf, out) == EOF)
	  return 1;
    }
  else
    {
      size_t n;
      while ((n = fread (buf, 1, size, in)) != 0)
	if (fwrite (buf, 1, n, out) != n)
	  return 1;
    }
  return ferror (in) || !feof (in);
}

static int
records (FILE *in, FILE *out, int train)
{
  unsigned row = 0;
  while (fgets (buf, sizeof buf, in))
    {
      char name[32];
      int value, n;
      if (sscanf (buf, "%31s %d", name, &value) != 2)
	return 1;
      if (train)
	{
	  n = snprintf (buf, sizeof buf, "%s=%d", name, value);
	  if (n < 0 || n >= (int) sizeof buf
	      || fprintf (out, "%u %s %04x\n", row, buf, row) < 0)
	    return 1;
	}
      else
	{
	  n = snprintf (buf, sizeof buf, "%08X", row);
	  if (n != 8 || fprintf (out, "%s %-12s %+d\n", buf, name, value) < 0)
	    return 1;
	}
      ++row;
    }
  return ferror (in) || !feof (in);
}

int
main (int argc, char **argv)
{
  FILE *in, *out;
  int failed = 0;
  if (argc != 2)
    return 2;
  in = fopen ("PROGDIR:input", "rb");
  out = fopen ("PROGDIR:output", "wb");
  if (!in || !out)
    return 3;

  if (strcmp (argv[1], "train") == 0)
    {
      static const unsigned sizes[] = { 1, 0, 64, 512, 4096, 8192 };
      for (unsigned i = 0; i < sizeof sizes / sizeof sizes[0]; ++i)
	if (copy (in, out, sizes[i]) || fseek (in, 0, SEEK_SET))
	  return 4;
      failed = records (in, out, 1);
    }
  else if (strcmp (argv[1], "chars") == 0)
    failed = copy (in, out, 1);
  else if (strcmp (argv[1], "lines") == 0)
    failed = copy (in, out, 0);
  else if (strcmp (argv[1], "small") == 0)
    failed = copy (in, out, 127);
  else if (strcmp (argv[1], "large") == 0)
    failed = copy (in, out, 6144);
  else if (strcmp (argv[1], "records") == 0)
    failed = records (in, out, 0);
  else
    return 5;

  failed |= fclose (in) != 0;
  failed |= fclose (out) != 0;
  return failed != 0;
}
