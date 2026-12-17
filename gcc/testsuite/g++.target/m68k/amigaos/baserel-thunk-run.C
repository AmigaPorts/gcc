// { dg-do run }
// { dg-skip-if "the 68000 has no -fbaserel32" { *-*-* } { "-fbaserel32" "-resident32" } { "" } }
// { dg-options "-O1 -m68000 -fbaserel" }
// A branch may not reach the function that a thunk calls.  It jumped through
// a0 instead, without loading it.

struct first { virtual void unused () {} long x; };
struct second { virtual long f (long n) { return n; } long y; };
struct both : first, second { long z = 40; long f (long) override; };

[[gnu::noipa]] long
both::f (long n)
{
  return z + n;
}

[[gnu::noipa]] long
call (second *p)
{
  return p->f (2);
}

int
main ()
{
  both b;
  return call (&b) == 42 ? 0 : 1;
}
