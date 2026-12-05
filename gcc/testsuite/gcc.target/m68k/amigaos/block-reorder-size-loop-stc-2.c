/* At -Os, the STC block reordering enters a loop with a jump to its bottom
   test only when the bottom falls through into the test in place of an
   unconditional jump (AmigaPorts/m68k-amigaos-gcc#466).  Neither loop here
   gains a jump: in CL the bottom ends in a conditional branch, and in FL
   the trace of the test ends with a jump to the bottom's trace, so the
   bottom would need a jump back.  */
/* { dg-do compile } */
/* { dg-options "-m68000 -Os -freorder-blocks-algorithm=stc" } */

extern int ptbl[4];
extern int ctbl[4];

void
cl (void)
{
  int *c = ctbl, *p = ptbl;

  for (;;)
    {
      p++;
      c++;
      if (*p && (c != p || *c))
	return;
    }
}

extern void h (void);
extern void k (int *);

void
fl (int c)
{
  int t = 0;

  if (c)
    h ();
  for (;;)
    {
      if (c)
	h ();
      k (&t);
    }
}

/* { dg-final { scan-assembler-times {\tjra } 1 } } */
