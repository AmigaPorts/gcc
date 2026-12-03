/* { dg-do run } */
/* { dg-options "-O2 -resident" } */
/* A __saveds function in a resident program, entered with another a4 as
   a hook is: ___restore_a4 finds the a4 of the program's own instance.  */

extern void abort (void);

int g = 42;

__saveds int hook (void)
{
  return g;
}

static int
call_with_null_a4 (int (*f) (void))
{
  int r;
  __asm__ volatile ("move.l a4,-(sp)\n\t"
		    "sub.l a4,a4\n\t"
		    "jsr (%1)\n\t"
		    "move.l (sp)+,a4\n\t"
		    "move.l d0,%0"
		    : "=d" (r)
		    : "a" (f)
		    : "d0", "d1", "a0", "a1", "memory");
  return r;
}

int
main (void)
{
  if (call_with_null_a4 (hook) != 42)
    abort ();
  return 0;
}
