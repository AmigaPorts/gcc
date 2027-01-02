/* { dg-do run } */
/* { dg-require-effective-target lto } */
/* { dg-skip-if "arguments are in registers" { *-*-* } { "-mregparm*" "-msasregparm" } } */
/* { dg-options "-O2 -w -flto -mno-local-regparm" } */

/* -mno-local-regparm of the file counts at link time, too: ADD finds its
   arguments behind the return address.  */

int x = 3, y = 4;
volatile int v;

static int __attribute__ ((noinline, noclone, noipa))
unrelated (int a)
{
  return a + v;
}

static int __attribute__ ((noinline, noclone))
add (int a, int b)
{
  char *args = (char *) __builtin_frame_address (0) + 8;
  v++;
  /* A and B are behind the saved frame pointer and the return address, which
     take 4 bytes each, even with -mshort.  */
  return *(int *) args == a && *(int *) (args + sizeof (int)) == b;
}

int
main (void)
{
  if (!add (x, y) || !add (y, x + unrelated (0)))
    __builtin_abort ();
  return 0;
}
