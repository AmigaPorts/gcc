/* A pure program (-resident) runs on its own copy of .data and .bss: a4
   points away from the data hunk, the pointers from data to data point
   into the copy, .bss starts zeroed, and a __saveds function entered with
   another a4 finds the copy.  Runs with the board's runtime;
   resident-data-newlib-run.c runs it with newlib.  */

/* { dg-do run } */
/* { dg-options "-resident" } */

extern void abort (void);

extern char __far __a4_init[];

int x = 1;
int *px = &x;
int zeroed[64];
const char *text = "text";

__saveds int hook (void)
{
  return *px;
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
  char *a4;
  __asm__ ("move.l a4,%0" : "=r" (a4));
  if (a4 == __a4_init)
    abort ();
  if (px != &x)
    abort ();
  for (int i = 0; i < 64; i++)
    if (zeroed[i])
      abort ();
  if (text[0] != 't')
    abort ();
  x = 7;
  if (call_with_null_a4 (hook) != 7)
    abort ();
  return 0;
}
