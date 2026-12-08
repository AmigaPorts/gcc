/* On the 68000 a long at an even address is legal.  A block that is
   known to be word aligned is compared with a constant as a long, and
   not with a call to memcmp or with four cmp.b: the check of an IFF
   chunk.  The literal is not loaded, and its alignment does not count.
   With a pointer of unknown alignment the comparison stays as it was,
   bytes or a call: a long at an odd address traps there.  */
/* { dg-do compile } */
/* { dg-options "-m68000 -O2 -fomit-frame-pointer" } */

typedef unsigned long ULONG;

struct chunk
{
  ULONG id;
  ULONG size;
};

int
is_form (const struct chunk *c)
{
  c = __builtin_assume_aligned (c, 2);
  return __builtin_memcmp (&c->id, "FORM", 4) == 0;
}

extern struct chunk hdr;

int
hdr_is_form (void)
{
  return __builtin_memcmp (&hdr.id, "FORM", 4) == 0;
}

int
unknown (const char *p)
{
  return __builtin_memcmp (p, "ILBM", 4) == 0;
}

/* { dg-final { scan-assembler-times "cmp\\.l #1179603533" 2 } } */
/* { dg-final { scan-assembler-not "cmp\\.l #1229734477" } } */
/* The comparison through the pointer is four bytes, and nothing reads a
   word or a long through it.  */
/* { dg-final { scan-assembler-times "cmp\\.b" 4 } } */
/* { dg-final { scan-assembler-not {\.[wl] [0-9]*\(a[0-7]\)} } } */
/* { dg-final { scan-assembler-not "FORM" } } */
