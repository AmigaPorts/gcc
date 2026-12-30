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
  int *frame = __builtin_frame_address (0);
  v++;
  /* The saved frame pointer, the return address, A and B.  */
  return frame[2] == a && frame[3] == b;
}

int
main (void)
{
  if (!add (x, y) || !add (y, x + unrelated (0)))
    __builtin_abort ();
  return 0;
}
