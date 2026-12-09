/* A structure that is the last argument of a call in a loop.  The copy
   loop must not tell CSE where its pointer ends: that is the stack
   pointer plus the size of the argument, and the pop after the call
   became a move of that register to sp, which keeps the frame
   pointer.  */
/* { dg-do compile } */
/* { dg-options "-m68000 -Os -fomit-frame-pointer" } */
/* { dg-final { scan-assembler "dbra" } } */
/* { dg-final { scan-assembler-not "link" } } */
/* { dg-final { scan-assembler-not {move\.l a[0-7],sp} } } */

struct s { long a[24]; };
void f1 (struct s);

void
h2 (struct s *p, int n)
{
  while (n--)
    f1 (*p++);
}
