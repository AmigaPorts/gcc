/* At -Os, the STC block reordering keeps the test of a counted loop at its
   bottom: the loop is entered with one jump and its body falls through
   into the test, instead of jumping back to a test at the top on every
   iteration (AmigaPorts/m68k-amigaos-gcc#466).  Both layouts have the same
   size.  STC is the -Os default on AmigaOS; the option names it anyway.  */
/* { dg-do compile } */
/* { dg-options "-m68000 -Os -freorder-blocks-algorithm=stc" } */

void
cpyw (char *d, const char *s, unsigned short n)
{
  while (n--)
    *d++ = *s++;
}

void
cpy (char *d, const char *s, unsigned long n)
{
  while (n--)
    *d++ = *s++;
}

/* { dg-final { scan-assembler {\tmove\.b \(a[01]\)\+,\(a[01]\)\+\n[^\n]*:\n\tdbra d[0-7],[^\n]*\n\trts} } } */
/* { dg-final { scan-assembler {\tmove\.b \(a[01]\)\+,\(a[01]\)\+\n[^\n]*:\n\tsubq\.l #1,d[0-7]\n\tjcc [^\n]*\n\trts} } } */
