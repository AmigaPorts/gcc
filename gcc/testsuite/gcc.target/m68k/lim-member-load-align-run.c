/* { dg-do run } */
/* { dg-options "-O2 -m68000" } */
/* { dg-additional-options "--param=lim-speculative-member-loads=1" { target { ! *-*-amigaos* } } } */

/* The access in every iteration works with any alignment.  The load behind the
   condition does not: it must stay there, or it is an address error on the
   68000.  */

struct state { int second, first; };
typedef struct state unaligned_state __attribute__ ((aligned (1)));

int __attribute__ ((noinline, noclone))
sum (void *p, char *q, int n)
{
  int s = 0;
  do
    {
      s += ((unaligned_state *) p)->first;
      if (*q++)
	s += ((struct state *) p)->second;
    }
  while (--n);
  return s;
}

struct { char pad; unaligned_state s; } b __attribute__ ((aligned (4)));
char q[4];

int
main (void)
{
  if (sum (&b.s, q, 3) != 0)
    __builtin_abort ();
  return 0;
}
