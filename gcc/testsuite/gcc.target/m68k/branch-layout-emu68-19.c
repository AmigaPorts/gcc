/* { dg-do run } */
/* { dg-options "-O2 -mbranch-layout=emu68" } */

/* Loops with a 32-bit counter in dbra or dbcc run the right number of
   times when the counter crosses a 16-bit boundary.  */

extern void abort (void);

static short buf[131080];

__attribute__ ((noipa)) unsigned int
count (unsigned int n)
{
  unsigned int s = 0;
  do
    s++;
  while (n-- != 0);
  return s;
}

__attribute__ ((noipa)) unsigned int
find (const short *p, unsigned int n, short k)
{
  const short *q = p;
  do
    if (*q++ == k)
      break;
  while (n-- != 0);
  return q - p;
}

static const unsigned int counts[]
  = { 0, 1, 65535, 65536, 65537, 131071, 131072, 131073 };

int
main (void)
{
  for (unsigned int i = 0; i < sizeof counts / sizeof counts[0]; i++)
    {
      unsigned int n = counts[i];
      if (count (n) != n + 1)
	abort ();
      if (find (buf, n, 1) != n + 1)
	abort ();
      buf[n] = 1;
      if (find (buf, n, 1) != n + 1)
	abort ();
      if (find (buf, n + 3, 1) != n + 1)
	abort ();
      buf[n] = 0;
    }
  return 0;
}
