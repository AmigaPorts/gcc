/* The inline strlen, strcmp and strncmp against plain loops: every length up
   to 9 at even and odd addresses, a difference at every position, characters
   above 0x7f, pointers that are used again afterwards, and the largest
   length that strncmp's loop counts.  */

/* { dg-do run } */

extern void abort (void);

#define MAX 9

static char x[MAX + 3], y[MAX + 3];

static int
sign (int value)
{
  return (value > 0) - (value < 0);
}

/* The sign of strncmp (a, b, n).  */

__attribute__ ((noipa)) static int
expected (const char *a, const char *b, unsigned long n)
{
  for (; n > 0; a++, b++, n--)
    {
      unsigned char ca = *a, cb = *b;
      if (ca != cb)
	return ca < cb ? -1 : 1;
      if (ca == 0)
	return 0;
    }
  return 0;
}

__attribute__ ((noipa)) static void
check_strlen (const char *a, unsigned long len)
{
  unsigned long result = __builtin_strlen (a);
  if (result != len || a[result] != 0)
    abort ();
  /* The terminator's address, and the size with it.  */
  if (a + __builtin_strlen (a) + 1 != a + len + 1)
    abort ();
}

__attribute__ ((noipa)) static void
check_strcmp (const char *a, const char *b)
{
  int want = expected (a, b, -1ul);
  if (sign (__builtin_strcmp (a, b)) != want)
    abort ();
  if ((__builtin_strcmp (a, b) == 0) != (want == 0))
    abort ();
}

#define CHECK_N(N)							\
  do									\
    {									\
      if (sign (__builtin_strncmp (a, b, N)) != expected (a, b, N))	\
	abort ();							\
    }									\
  while (0)

__attribute__ ((noipa)) static void
check_strncmp (const char *a, const char *b, unsigned long n)
{
  CHECK_N (2);
  CHECK_N (5);
  CHECK_N (MAX);
  CHECK_N (300);
  CHECK_N (n);
}

/* 65536 characters are the most that the loop counts, and 65537 are a call.
   A and B differ only at INDEX.  */

__attribute__ ((noipa)) static void
check_long (const char *a, const char *b, unsigned long index)
{
  if ((__builtin_strncmp (a, b, 65535) != 0) != (index < 65535)
      || (__builtin_strncmp (a, b, 65536) != 0) != (index < 65536)
      || (__builtin_strncmp (a, b, 65537) != 0) != (index < 65537))
    abort ();
}

/* Strings that gcc knows, as the first or the second argument, on both sides
   of the length up to which it compares with immediates.  */

#define CHECK_CONSTANT(S, N)						\
  do									\
    {									\
      if (sign (__builtin_strcmp (a, S)) != expected (a, S, -1ul)	\
	  || sign (__builtin_strcmp (S, a)) != expected (S, a, -1ul)	\
	  || sign (__builtin_strncmp (a, S "xyz", N))			\
	     != expected (a, S "xyz", N)				\
	  || sign (__builtin_strncmp (S "xyz", a, N))			\
	     != expected (S "xyz", a, N))				\
	abort ();							\
    }									\
  while (0)

__attribute__ ((noipa)) static void
check_constant (const char *a)
{
  CHECK_CONSTANT ("bcd", 4);
  CHECK_CONSTANT ("bcde", 5);
  CHECK_CONSTANT ("bcdef", 6);
  CHECK_CONSTANT ("bcdefghi", 9);
}

/* memcmp doesn't stop at a zero.  */

__attribute__ ((noipa)) static void
check_memcmp (const char *a, int want5, int want6)
{
  if (sign (__builtin_memcmp (a, "bc\0de", 5)) != want5
      || sign (__builtin_memcmp ("bc\0de", a, 5)) != -want5
      || sign (__builtin_memcmp (a, "bc\0de", 6)) != want6)
    abort ();
}

/* More values than registers, live across the loops.  */

__attribute__ ((noipa)) static long
pressure (const char *a, const char *b, long *v)
{
  long c = v[0], d = v[1], e = v[2], f = v[3], g = v[4], h = v[5];
  long r = __builtin_strcmp (a, b) == 0;
  r += __builtin_strlen (a) + __builtin_strlen (b);
  r += __builtin_strncmp (a, b, 7) == 0;
  return r + c + 2 * d + 3 * e + 4 * f + 5 * g + 6 * h + (a[0] == b[0]);
}

int
main (void)
{
  static const char other[] = { 1, 'a', 0x7f, (char) 0x80, (char) 0xff };
  long v[] = { 1, 2, 3, 4, 5, 6 };

  for (int len = 0; len <= MAX; len++)
    for (int offset = 0; offset < 4; offset++)
      {
	char *a = x + (offset & 1), *b = y + (offset >> 1);
	for (int i = 0; i < len; i++)
	  a[i] = b[i] = 'b' + i;
	a[len] = b[len] = 0;

	check_strlen (a, len);
	check_strcmp (a, b);
	check_strncmp (a, b, len);
	check_constant (a);
	if (pressure (a, b, v) != 2 * len + 2 + 91 + 1)
	  abort ();

	for (int i = 0; i < len; i++)
	  {
	    char old = b[i];
	    for (unsigned j = 0; j < sizeof other; j++)
	      {
		b[i] = other[j];
		check_strcmp (a, b);
		check_strcmp (b, a);
		check_strncmp (a, b, i);
		check_strncmp (b, a, i + 1);
	      }
	    b[i] = 0;
	    check_strlen (b, i);
	    check_strcmp (a, b);
	    check_strcmp (b, a);
	    check_strncmp (a, b, i + 1);
	    check_constant (b);
	    b[i] = old;
	  }
      }

  check_constant ("bcd\xff");
  check_constant ("bcde\xff");
  check_constant ("bcde\x01");

  check_memcmp ("bc\0de", 0, 0);
  check_memcmp ("bc\0de\xff", 0, 1);
  check_memcmp ("bc\0df", 1, 1);
  check_memcmp ("bc\0dd", -1, -1);
  check_memcmp ("bc\0\xff", 1, 1);

  char *a = __builtin_malloc (65538), *b = __builtin_malloc (65538);
  if (!a || !b)
    abort ();
  __builtin_memset (a, 'x', 65538);
  __builtin_memset (b, 'x', 65538);
  for (unsigned long index = 65534; index < 65538; index++)
    {
      b[index] = 'y';
      check_long (a, b, index);
      check_long (b, a, index);
      b[index] = 'x';
    }
  return 0;
}
