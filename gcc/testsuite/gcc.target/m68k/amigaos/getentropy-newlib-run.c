/* getentropy() fills up to 256 bytes, and no more, with bytes that differ
   from call to call; above 256 it fails with EIO, as with glibc.
   arc4random(), which newlib seeds from it, links and runs.  */
/* { dg-do run } */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int fails;

static void
fail (const char *what)
{
  printf ("%s\n", what);
  fails++;
}

int
main (void)
{
  unsigned char a[260], b[260];
  int i, all_same;

  memset (a, 0x5a, sizeof a);
  if (getentropy (a, 256) != 0)
    fail ("getentropy (256) failed");
  for (i = 256; i < 260; i++)
    if (a[i] != 0x5a)
      fail ("getentropy (256) wrote past the end");

  /* odd lengths and an odd address */
  memset (b, 0x5a, sizeof b);
  if (getentropy (b + 1, 7) != 0)
    fail ("getentropy (7) failed");
  if (b[0] != 0x5a || b[8] != 0x5a)
    fail ("getentropy (7) wrote outside the buffer");

  if (getentropy (b, 0) != 0)
    fail ("getentropy (0) failed");

  errno = 0;
  if (getentropy (b, 257) != -1 || errno != EIO)
    fail ("getentropy (257) did not fail with EIO");

  if (getentropy (b, 256) != 0)
    fail ("second getentropy (256) failed");
  if (memcmp (a, b, 256) == 0)
    fail ("two calls gave the same bytes");

  all_same = 1;
  for (i = 1; i < 256; i++)
    if (a[i] != a[0])
      all_same = 0;
  if (all_same)
    fail ("getentropy gave 256 equal bytes");

  if (arc4random () == arc4random () && arc4random () == arc4random ())
    fail ("arc4random () repeats");
  for (i = 0; i < 100; i++)
    if (arc4random_uniform (10) >= 10)
      fail ("arc4random_uniform (10) out of range");

  return fails != 0;
}
