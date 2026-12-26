/* A tail call to machine code in the data section.  With -fbaserel the
   address of the array is relative to a4, which a direct jump can't take:
   "unrecognizable insn".  The address goes in a register.  */

/* { dg-do run } */
/* { dg-options "-O2 -fbaserel" } */

static unsigned short code[] = { 0x7001, 0x4e75 };	/* moveq #1,d0; rts */

[[gnu::noipa]] int
jump_code (void)
{
  return ((int (*) (void)) code) ();
}

int
main (void)
{
  __asm__ volatile ("" : "+m" (code));
  return jump_code () != 1;
}
