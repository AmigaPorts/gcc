/* libgcc's soft-float arithmetic is weak on AmigaOS: a definition of the
   program's, or of its C library's, as libnix's and clib2's libm have with
   calls to the ROM's math libraries, wins.  The compares stay libgcc's.  */

/* { dg-do run } */
/* { dg-skip-if "the 68000 has no -fbaserel32, the 6888x does it inline" { *-*-* } { "-fbaserel32" "-resident32" "-m68881" } { "" } } */
/* { dg-options "-m68000 -O2" } */

extern void abort (void);

double
__adddf3 (double x, double y)
{
  (void) x;
  (void) y;
  return 42.0;
}

volatile double a = 1.0, b = 2.0;

int
main (void)
{
  if (a + b != 42.0 || a * b != 2.0 || !(a < b))
    abort ();
  return 0;
}
