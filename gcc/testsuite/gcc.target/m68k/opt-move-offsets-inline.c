/* { dg-do compile } */
/* { dg-skip-if "requires 68020 unaligned accesses" { *-*-* } { "-m68000" "-m68010" "-mcpu=*" "-mstrict-align" } { "" } } */
/* { dg-options "-O2 -m68020-60" } */
/* A fixed displacement from the same pointer establishes the direction
   even when neither argument is the original pointer.  */

void
move_down (char *p)
{
  __builtin_memmove (p + 2, p + 4, 64);
}

void
move_up (char *p)
{
  __builtin_memmove (p + 4, p + 2, 64);
}

/* { dg-final { scan-assembler-not "memmove" } } */
/* { dg-final { scan-assembler {_move_down:[^:]*move\.l \(a[0-6]\)\+,\(a[0-6]\)\+} { target m68k*-*-amigaos* } } } */
/* { dg-final { scan-assembler {_move_up:[^:]*move\.l -\(a[0-6]\),-\(a[0-6]\)} { target m68k*-*-amigaos* } } } */
