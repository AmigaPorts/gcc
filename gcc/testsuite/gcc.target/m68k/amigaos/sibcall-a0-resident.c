/* A sibcall's target is loaded into a0 (STATIC_CHAIN_REGNUM) unless it is a
   direct call that m68k_symbolic_jump can branch to.
   With -resident only data is addressed from a4: a direct target is
   called and jumped to by name, as without it, also when a pointer
   argument is in a0 under -mregparm=3.  sibcall-a0-pcrel.c has the
   calls through a register.  */

/* { dg-do compile } */
/* { dg-skip-if "amiga register-parameter ABI" { ! { m68k-*-amigaos* } } } */
/* { dg-options "-m68000 -Os -fomit-frame-pointer -mregparm=3 -resident" } */

typedef unsigned long ulong;

extern ulong ext_ptr (void *p);
extern ulong ext_int (ulong x);

ulong
dir_ptr (void *p)
{
  return ext_ptr (p);
}

ulong
dir_int (ulong x)
{
  return ext_int (x);
}

/* Both tail calls are direct jumps.  */
/* { dg-final { scan-assembler-times "jra _ext_ptr" 1 } } */
/* { dg-final { scan-assembler-times "jra _ext_int" 1 } } */
/* { dg-final { scan-assembler-not "lea _ext_" } } */
/* { dg-final { scan-assembler-not "jmp \\(a\[01\]\\)" } } */
/* { dg-final { scan-assembler-not "jsr" } } */
