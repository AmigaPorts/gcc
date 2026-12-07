/* A comparison of an address register with 0, as a value: with a free
   data register the 68000 sets the flags with a move to it.  That
   register must not be the one of the result, which is cleared first.  */
/* { dg-do run } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer" } */

extern void abort (void);

__attribute__ ((noipa)) int
nonnull (void *p)
{
  __asm__ volatile ("" : "+a" (p));
  return p != 0;
}

__attribute__ ((noipa)) int
isnull (void *p)
{
  __asm__ volatile ("" : "+a" (p));
  return p == 0;
}

__attribute__ ((noipa)) int
negative (void *p)
{
  __asm__ volatile ("" : "+a" (p));
  return (long) p < 0;
}

__attribute__ ((noipa)) int
sum (void *p, void *q, int a, int b, int c, int d)
{
  __asm__ volatile ("" : "+a" (p), "+a" (q));
  return (p != 0) + (q == 0) * 2 + a + b + c + d;
}

int
main (void)
{
  static void *const v[] = { 0, (void *) 1, (void *) 0x100, (void *) 0x10000,
			     (void *) 0x1000000, (void *) 0x80000000,
			     (void *) 0xffffff00, (void *) 0xffffffff };
  for (unsigned i = 0; i < sizeof v / sizeof v[0]; i++)
    {
      if (nonnull (v[i]) != (v[i] != 0))
	abort ();
      if (isnull (v[i]) != (v[i] == 0))
	abort ();
      if (negative (v[i]) != ((long) v[i] < 0))
	abort ();
      for (unsigned j = 0; j < sizeof v / sizeof v[0]; j++)
	if (sum (v[i], v[j], 10, 20, 30, 40)
	    != (v[i] != 0) + (v[j] == 0) * 2 + 100)
	  abort ();
    }
  return 0;
}
