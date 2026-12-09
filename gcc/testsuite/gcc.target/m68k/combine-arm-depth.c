/* This compiles at -O2 for the 68040.  combine split an expression in
   decode on whether second, which is 0 or 2, is nonzero.  The arm for
   nonzero simplified to a form that the cost tables of the 68040 and
   68060 price above the expression it came from, so combine turned it
   back into that expression and split it again, one level deeper each
   time, until cc1 ran out of stack.  */
/* { dg-do compile } */
/* { dg-options "-m68040 -O2" } */

enum kind { KIND_FIRST } first;
enum kind second;
int position;
char *buffer;

void
decode (void)
{
  unsigned char bit = position;

  bit >>= 7;
  first = bit;
  second = 2 * first;
  bit = buffer[position];
  bit >>= 7;
  second += bit || second;
}
