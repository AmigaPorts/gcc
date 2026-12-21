// { dg-do run }
// { dg-options "-O2 -Wno-ignored-attributes" }
// C++ takes pointers to saveallregs and to ordinary functions as the same
// type, so a call through one must not rely on the attribute.  A direct call
// may, also when it goes to the thunk of a virtual function.

extern "C" void abort ();

typedef __saveallregs void sar_fn ();
typedef void plain_fn ();

static int calls;

// Change the registers that callers of a saveallregs function may use.
#define CLOBBER								\
  __asm__ volatile ("moveq #-1,%%d0\n\tmoveq #-1,%%d1\n\t"		\
		    "sub.l %%a0,%%a0\n\tsub.l %%a1,%%a1"		\
		    ::: "d0", "d1", "a0", "a1")

[[gnu::noipa]] void plain () { calls++; CLOBBER; }
[[gnu::noipa]] __saveallregs void sar () { calls++; CLOBBER; }

// Values in all of them across CALL.
#define CHECK(CALL)							\
  do									\
    {									\
      long memory[2] = { 30, 40 };					\
      register long in_d0 __asm ("d0") = 10;				\
      register long in_d1 __asm ("d1") = 20;				\
      register long *in_a0 __asm ("a0") = memory;			\
      register long *in_a1 __asm ("a1") = memory + 1;			\
      __asm__ ("" : "+d" (in_d0), "+d" (in_d1), "+a" (in_a0),		\
	       "+a" (in_a1));						\
      long x = in_d0, y = in_d1, *px = in_a0, *py = in_a1;		\
      int before = calls;						\
      CALL;								\
      if (x != 10 || y != 20 || *px != 30 || *py != 40			\
	  || calls != before + 1)					\
	abort ();							\
    }									\
  while (0)

// One instance for both types.
template<class T> struct box { T *p; };
box<sar_fn> sar_box = { sar };
box<plain_fn> plain_box = { plain };

template<class T> [[gnu::noipa]] void
invoke (T *f)
{
  CHECK (f ());
}

struct other { virtual void o () {} long x[3]; };
struct base { virtual __saveallregs void f () = 0; long y; };

// An override without the attribute.
struct without : base { void f () override; };
[[gnu::noipa]] void without::f () { calls++; CLOBBER; }

// Thunks that add a constant, and an offset from the vtable.
struct second : other, base { __saveallregs void f () override; };
[[gnu::noipa]] __saveallregs void second::f () { calls++; CLOBBER; }
struct with_virtual : other, virtual base { __saveallregs void f () override; };
[[gnu::noipa]] __saveallregs void with_virtual::f () { calls++; CLOBBER; }

[[gnu::noipa]] void
virtual_call (base *b)
{
  CHECK (b->f ());
}

// Calls that the compiler can make directly.
[[gnu::noipa]] void
known_second ()
{
  second s;
  base *b = &s;
  CHECK (b->f ());
}

[[gnu::noipa]] void
known_virtual ()
{
  with_virtual s;
  base *b = &s;
  CHECK (b->f ());
}

[[gnu::noipa]] void
member_pointer (base *b, __saveallregs void (base::*f) ())
{
  CHECK ((b->*f) ());
}

[[gnu::noipa]] void
conditional (bool c)
{
  CHECK ((c ? (plain_fn *) sar : plain) ());
}

int
main ()
{
  CHECK (sar ());
  CHECK (plain ());
  CHECK (sar_box.p ());
  CHECK (plain_box.p ());
  invoke<sar_fn> (sar);
  invoke<plain_fn> (plain);
  conditional (true);
  conditional (false);

  without w;
  second s;
  with_virtual v;
  virtual_call (&w);
  virtual_call (&s);
  virtual_call (&v);
  known_second ();
  known_virtual ();
  member_pointer (&w, &base::f);
  member_pointer (&s, &base::f);
  member_pointer (&v, &base::f);
  return 0;
}
