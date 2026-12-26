/* Large frames can use r12 to address the caller's stack.  Preserve
   the library base across the frame allocation for __restore_r13.  */
/* { dg-do compile { target powerpc-*-morphos* } } */
/* { dg-options "-O2 -mbaserel32 -noixemul" } */

extern void consume (char *);

void __saveds
big (void)
{
  char buf[70000];
  consume (buf);
}

/* { dg-final { scan-assembler {mtctr 12.*mfctr 12.*bl __restore_r13} } } */
