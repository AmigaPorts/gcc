/* Verify synchronous unwinding through calls with different amounts of
   stack arguments.  */
/* { dg-do run } */
/* { dg-options "-O2 -fexceptions -fomit-frame-pointer -fno-asynchronous-unwind-tables -fno-dwarf2-cfi-asm -fdump-rtl-dwarf2" } */
/* { dg-additional-options "-mno-accumulate-outgoing-args" { target ia32 } } */
/* The ten pushed arguments of the call in forward must leave only the
   last CFA offset.  */
/* { dg-final { scan-rtl-dump "Removed a CFA offset superseded" "dwarf2" { target { m68k*-*-* || ia32 } } } } */

static int cleanups;

struct guard
{
  ~guard () { ++cleanups; }
};

__attribute__ ((noipa)) int
fail (int a, int b, int c, int d, int e, int f, int g, int h, int i, int j)
{
  if (j)
    throw a + b + c + d + e + f + g + h + i + j;
  return 1;
}

__attribute__ ((noipa)) int
forward (int n)
{
  volatile int saved = n;
  int value = fail (1, 1, 2, 3, 4, 5, 6, 7, 8, n);
  return value + saved;
}

__attribute__ ((noipa)) int
run (int n)
{
  volatile int saved = n;
  guard outer;
  try
    {
      guard inner;
      return forward (n);
    }
  catch (int value)
    {
      if (value != 37 + saved || cleanups != 3)
	__builtin_abort ();
      throw;
    }
}

int
main ()
{
  if (run (0) != 1 || cleanups != 2)
    __builtin_abort ();
  try
    {
      run (5);
      __builtin_abort ();
    }
  catch (int value)
    {
      if (value != 42 || cleanups != 4)
	__builtin_abort ();
    }
}
