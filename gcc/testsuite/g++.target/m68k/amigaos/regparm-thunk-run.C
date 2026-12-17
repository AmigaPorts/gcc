// { dg-do run }
// { dg-options "-O1 -mregparm" }
// With -mregparm, "this" is in a0: a thunk has to adjust it there, and keep
// the other arguments.  At -O2, the caller may call the functions directly.

struct first { virtual void unused () {} long x[3]; };

struct second
{
  virtual long f (long, long, second *) = 0;
  virtual __stdargs long on_stack (long, long) = 0;
  virtual long variadic (long, ...) = 0;
  long y;
};

// The second base is at a fixed offset, or at one that the vtable holds.
struct fixed : first, second
{
  long z = 1000;
  long f (long, long, second *) override;
  __stdargs long on_stack (long, long) override;
  long variadic (long, ...) override;
};

struct in_vtable : first, virtual second
{
  long z = 2000;
  long f (long, long, second *) override;
  __stdargs long on_stack (long, long) override;
  long variadic (long, ...) override;
};

#define DEFINE(CLASS)							\
[[gnu::noipa]] long							\
CLASS::f (long a, long b, second *p)					\
{									\
  return p == this ? z + a * 10 + b : 0;				\
}									\
[[gnu::noipa]] __stdargs long						\
CLASS::on_stack (long a, long b)					\
{									\
  return z + a * 10 + b;						\
}									\
[[gnu::noipa]] long							\
CLASS::variadic (long a, ...)						\
{									\
  __builtin_va_list ap;							\
  __builtin_va_start (ap, a);						\
  long b = __builtin_va_arg (ap, long);					\
  __builtin_va_end (ap);						\
  return z + a * 10 + b;						\
}

DEFINE (fixed)
DEFINE (in_vtable)

[[gnu::noipa]] void
check (second *p, long z)
{
  if (p->f (1, 2, p) != z + 12 || p->on_stack (3, 4) != z + 34
      || p->variadic (5, 6L) != z + 56)
    __builtin_abort ();
}

__stdargs int
main ()
{
  fixed a;
  in_vtable b;
  check (&a, 1000);
  check (&b, 2000);
  return 0;
}
