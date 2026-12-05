/* At -Os, the simple block reordering lets the bottom of a loop fall
   through into its test before the block in front of the loop does only
   when the bottom ends in an unconditional jump
   (AmigaPorts/m68k-amigaos-gcc#466).  The bottom of this loop ends in a
   conditional branch, which it keeps either way, so the loop does not
   gain a jump to enter it.  */
/* { dg-do compile } */
/* { dg-options "-m68000 -Os -fomit-frame-pointer -freorder-blocks-algorithm=simple" } */

extern int g (int);

int
dw (int *p, int n)
{
  int s = 0;

  do
    {
      if (*p & 1)
	s += g (*p);
      else
	s -= *p;
      p++;
    }
  while (--n);
  return s;
}

/* { dg-final { scan-assembler-times {\tjra } 1 } } */
