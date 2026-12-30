/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer" } */
/* { dg-skip-if "arguments are in registers" { *-*-* } { "-mregparm*" "-msasregparm" "-mno-local-regparm" } } */

/* The type of the call has an attribute and that of the function has none.
   Outside of AmigaOS the call then passed the arguments on the stack, but ADD
   took them from registers.  */

typedef int fn (int, int *) __attribute__ ((nonnull));

int x;

static int __attribute__ ((noinline))
add (int a, int *b)
{
  x = a;
  return a * 3 + *b;
}

int
call_add (int a, int *p)
{
  return ((fn *) add) (a, p) + ((fn *) add) (x, p);
}

/* The call has nothing to take from the stack again.  */
/* { dg-final { scan-assembler-not {addq?\.[wl] #[0-9]+,%?sp|lea \([0-9]+,%?sp\),%?sp} } } */
