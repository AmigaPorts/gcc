/* The address of a symbol plus a constant is one lea into an address
   register.  The cost of adding a symbol to a register was below the cost
   of the symbol itself, so the constant went into the register and the
   symbol was added to it (AmigaPorts/m68k-amigaos-gcc#465).  */
/* { dg-do compile } */
/* { dg-options "-m68000 -Os" } */

static const unsigned long tab[10]
  = { 1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000,
      1000000000 };

unsigned long
walk (unsigned long v)
{
  const unsigned long *p = tab + 10;
  unsigned long n = 0;

  while (--p >= tab)
    while (v >= *p)
      {
	v -= *p;
	n++;
      }
  return n;
}

/* { dg-final { scan-assembler {\tlea _?tab\+40,a[0-6]} } } */
/* { dg-final { scan-assembler-not {add\.l #_?tab} } } */
