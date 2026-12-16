// { dg-do run }
// { dg-options "-O2 -mregparm-stack-entry" }

// Call C++ functions by both of their entries, the second one under the
// usual mangled name: member functions, constructors, which can be aliases,
// template instances, which are weak, and class arguments, which are
// passed by reference.

extern "C" void abort ();

#define REG __attribute__ ((regparm (2), noipa))
#define STACK(NAME) __asm ("_" NAME) __attribute__ ((stkparm))

struct object
{
  long x;
  REG object (long a, long b, long c);
  REG object (const object &o);
  REG ~object ();
  REG long member (long a, long b, long c);
};

static int alive;

object::object (long a, long b, long c) : x (a * 100 + b * 10 + c) { alive++; }
object::object (const object &o) : x (o.x) { alive++; }
object::~object () { alive--; }
long object::member (long a, long b, long c) { return x - a * 100 - b * 10 - c; }

REG long by_reference (long a, object o, long b) { return a + o.x + b; }
REG long only_reference (object o) { return o.x; }

template<typename T> REG T instance (T a, T b, T c) { return a * 100 + b * 10 + c; }
template long instance<long> (long, long, long);

// The same functions, called with every argument on the stack.
void stack_ctor (void *self, long, long, long) STACK ("_ZN6objectC1Elll");
void stack_dtor (void *self) STACK ("_ZN6objectD1Ev");
long stack_member (void *self, long, long, long) STACK ("_ZN6object6memberElll");
long stack_by_reference (long, object, long) STACK ("_Z12by_referencel6objectl");
long stack_only_reference (object) STACK ("_Z14only_reference6object");
long stack_instance (long, long, long) STACK ("_Z8instanceIlET_S0_S0_S0_");

int
main ()
{
  {
    object o (1, 2, 3);
    if (o.x != 123 || o.member (1, 2, 1) != 2)
      abort ();
    if (stack_member (&o, 1, 2, 1) != 2)
      abort ();
    if (by_reference (1, o, 2) != 126 || stack_by_reference (1, o, 2) != 126)
      abort ();
    if (only_reference (o) != 123 || stack_only_reference (o) != 123)
      abort ();
    if (instance (4L, 5L, 6L) != 456 || stack_instance (4, 5, 6) != 456)
      abort ();
  }
  if (alive)
    abort ();

  long memory;
  stack_ctor (&memory, 7, 8, 9);
  if (memory != 789 || alive != 1)
    abort ();
  stack_dtor (&memory);
  if (alive)
    abort ();
  return 0;
}
