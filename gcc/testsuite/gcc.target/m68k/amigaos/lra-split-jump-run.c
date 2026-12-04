/* { dg-do run } */
/* { dg-options "-m68000 -O2 -funroll-loops -fbaserel -fdump-rtl-reload" } */
/* With a4 kept for -fbaserel, the unrolled loop has no address register
   left for a reload that a conditional jump reads through, in a block
   that runs less often than the other uses of a pointer of the loop.
   LRA splits that pointer around the reload in place of spilling it, so
   the reload's range ends in the jump: the restores go to the starts of
   both successors, and the save must stay.  */
/* { dg-final { scan-rtl-dump "instead of spilling" "reload" } } */

extern void abort (void);

char buf[64];

int
main (void)
{
  int i;

  __builtin_strcpy (buf, "mystring");
  if (__builtin_strcmp (buf, "mystring") != 0)
    abort ();

  for (i = 0; i < 16; ++i)
    {
      __builtin_strcpy (buf + i, "mystring");
      if (__builtin_strcmp (buf + i, "mystring") != 0)
	abort ();
    }

  return 0;
}
