/* The symbols that weak-external-run.c finds defined.  */

struct s { long a, b; };

long var = 10;
struct s a_struct = { 20, 21 };
long array[] = { 30, 31 };
long var2 = 50;

/* Through a pointer, as -mpcrel doesn't reach data in another hunk.  */
void
func (void)
{
  long *volatile p;
  __asm__ ("move.l #_var,%0" : "=m" (p));
  ++*p;
}

long value (long a) { return a + 40; }
