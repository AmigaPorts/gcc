/* { dg-do run } */
/* { dg-options "-O2 -m68020-60" } */
/* Only a proven constant displacement fixes the copy direction.  */

static unsigned char a[4200] __attribute__ ((aligned (4)));

__attribute__ ((noipa)) void
forward (unsigned char *p)
{
  __builtin_memmove (p + 17, p + 19, 63);
}

__attribute__ ((noipa)) void
backward (unsigned char *p)
{
  __builtin_memmove (p + 19, p + 17, 63);
}

__attribute__ ((noipa)) void
negative (unsigned char *p)
{
  __builtin_memmove (p, p - 4, 128);
}

__attribute__ ((noipa)) void
large (unsigned char *p)
{
  p = __builtin_assume_aligned (p, 4);
  __builtin_memmove (p + 64, p, 4096);
}

__attribute__ ((noipa)) void
unknown (unsigned char *p, unsigned char *q)
{
  __builtin_memmove (p, q, 128);
}

static void
init (void)
{
  for (unsigned i = 0; i < sizeof a; ++i)
    a[i] = (unsigned char) (7 * i + (i >> 8));
}

static void
check (unsigned dst, unsigned src, unsigned n)
{
  for (unsigned i = 0; i < sizeof a; ++i)
    {
      unsigned j = i >= dst && i < dst + n ? i - dst + src : i;
      if (a[i] != (unsigned char) (7 * j + (j >> 8)))
	__builtin_abort ();
    }
}

int
main (void)
{
  init ();
  forward (a);
  check (17, 19, 63);
  init ();
  backward (a);
  check (19, 17, 63);
  init ();
  negative (a + 4);
  check (4, 0, 128);
  init ();
  large (a);
  check (64, 0, 4096);
  init ();
  unknown (a + 9, a + 8);
  check (9, 8, 128);
  init ();
  unknown (a + 8, a + 9);
  check (8, 9, 128);
  return 0;
}
