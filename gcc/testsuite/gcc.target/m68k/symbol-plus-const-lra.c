/* The register allocator replaces a pseudo that holds the address of dst
   with the symbol, and the address dst + 10 then is a constant loaded
   into a register and the symbol added to it.  late_combine makes them
   one lea again, when adding a symbol does not cost less than the symbol
   (AmigaPorts/m68k-amigaos-gcc#465).  */
/* { dg-do compile } */
/* { dg-options "-m68000 -Os" } */

typedef union { unsigned char v[88]; } a1_t;

a1_t src;

void
check (void)
{
  static a1_t dst = {{ [0 ... 87] = 0xaa }};
  int i;

  __builtin_memcpy (dst.v + 8, src.v + 8, 2);
  asm ("" : : : "memory");
  for (i = 0; i < 8; i++)
    if (dst.v[i] != 0xaa)
      __builtin_abort ();
  for (; i < 10; i++)
    if (dst.v[i] != src.v[i])
      __builtin_abort ();
  for (; i < sizeof (dst.v); i++)
    if (dst.v[i] != 0xaa)
      __builtin_abort ();
}

/* { dg-final { scan-assembler {\tlea _?dst\.[0-9]+\+10,a[0-6]} } } */
/* { dg-final { scan-assembler-not {add\.l #_?dst} } } */
