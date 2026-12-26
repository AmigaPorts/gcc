/* A linear argument list with no named parameters starts on the stack.  */
/* { dg-do compile } */
/* { dg-options "-O2 -std=gnu23" } */

extern void send (...) __attribute__ ((linearvarargs));

void
call (int first, int second)
{
  send (first, second);
}

/* { dg-final { scan-assembler {stw 3,8\(1\)} } } */
/* { dg-final { scan-assembler {stw 4,12\(1\)} } } */
