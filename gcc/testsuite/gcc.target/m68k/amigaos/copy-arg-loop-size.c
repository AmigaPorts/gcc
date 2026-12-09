/* A struct that is passed by value is copied to the stack with a dbra
   loop, not with a call to memcpy.  While the arguments of a call are
   pushed, a loop in the RTL is not possible; m68k_block_copy_loop is the
   same loop as one insn.  */
/* { dg-do compile } */
/* { dg-options "-m68000 -Os -fomit-frame-pointer" } */

struct s { long a[24]; };

void f (struct s, int);

void
g (struct s *p, int i)
{
  f (*p, i);
}

/* { dg-final { scan-assembler-not "memcpy" } } */
/* { dg-final { scan-assembler-times "dbra" 1 } } */
/* { dg-final { scan-assembler-times "move\\.l \\(a\[0-7\]\\)\\+,\\(a\[0-7\]\\)\\+" 4 } } */
