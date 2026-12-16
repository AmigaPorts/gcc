/* { dg-do compile } */
/* { dg-skip-if "requires 68020 unaligned accesses" { *-*-* } { "-m68000" "-m68010" "-mcpu=*" "-mstrict-align" } { "" } } */
/* { dg-options "-O2 -m68020" } */
/* A fixed displacement from the same pointer establishes the direction
   even when neither argument is the original pointer.  */

void
move_down (char *p)
{
  __builtin_memmove (p + 2, p + 4, 128);
}

void
move_up (char *p)
{
  __builtin_memmove (p + 4, p + 2, 128);
}

/* { dg-final { scan-assembler-not "memmove" } } */
