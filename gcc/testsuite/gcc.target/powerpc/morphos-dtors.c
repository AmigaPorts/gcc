/* { dg-do link { target powerpc-*-morphos* } } */
/* { dg-options "-O2 -mclib=ixemul -mbaserel32" } */

/* Both MorphOS startup libraries call __fini.  Its destructor loop counts
   entries from crtbegin's local sentinel up to crtend's terminator.
   In a MorphOS executable these symbols are section relative, so with
   two destructors the terminator must be at 3 * sizeof (void *).  */

volatile int first, second;

void __attribute__ ((destructor))
d1 (void)
{
  ++first;
}

void __attribute__ ((destructor))
d2 (void)
{
  ++second;
}

int
main (void)
{
  return 0;
}

/* { dg-final { scan-symbol "00000000.d.__DTOR_LIST__" } } */
/* { dg-final { scan-symbol "0000000c.D.__DTOR_END__" } } */
