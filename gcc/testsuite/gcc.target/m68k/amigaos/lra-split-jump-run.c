/* { dg-do run } */
/* { dg-options "-m68000 -O2 -funroll-loops -fbaserel -fdump-rtl-reload" } */
/* With a4 kept for -fbaserel, the unrolled loop has no address register
   left for a reload that a conditional jump reads through.  A split of
   a pointer around that reload would end in the jump and put the
   restores at the starts of its successors, but an edge to one of them
   is critical: a restore there would also run on the other path into
   that block.  LRA must spill in place of the split.  */
/* { dg-final { scan-rtl-dump-not "instead of spilling" "reload" } } */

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
