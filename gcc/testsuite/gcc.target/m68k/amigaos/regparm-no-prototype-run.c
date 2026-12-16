/* { dg-do run } */
/* { dg-skip-if "not supported" { *-*-* } { "-flto" } { "" } } */
/* { dg-additional-options "-std=gnu17 -Wno-old-style-definition -mregparm -mregparm-stack-entry" } */
/* With -mmangle-regparm, the name of a function without a prototype can't say
   which registers its arguments are in.  They are on the stack, where the
   function's plain name expects them.  */

#define NOIPA __attribute__ ((noipa))

/* Declared without a prototype, defined with one below.  */
long prototyped ();
/* An old-style definition.  */
long old_style ();

int
main (void)
{
  if (prototyped (1L, 2L, 3L) != 123 || old_style (4L, 5L, 6L) != 456)
    __builtin_abort ();
  return 0;
}

NOIPA long
prototyped (long a, long b, long c)
{
  return a * 100 + b * 10 + c;
}

NOIPA long
old_style (a, b, c)
     long a, b, c;
{
  return a * 100 + b * 10 + c;
}
