/* Static objects are destroyed in the reverse order of the completion of
   their constructors, whether they are global or local to a function.  A
   function static first used in the constructor of a global object is
   complete before that global, so it is destroyed after it.  */
/* { dg-do run } */

#include <stdlib.h>

static int made;
static int expected;

static void helper ();

struct S
{
  int id;
  S (bool use_helper = false)
  {
    if (use_helper)
      helper ();
    id = expected = ++made;
  }
  ~S ()
  {
    if (id != expected--)
      abort ();
  }
};

static void
helper ()
{
  static S s;
}

static void
all_destroyed ()
{
  if (made != 5 || expected != 0)
    abort ();
}

/* Registered before any object is complete, so it runs last.  */
struct Check
{
  Check () { atexit (all_destroyed); }
};

static Check check;
static S user (true);
static S global;

static void
local ()
{
  static S s;
}

int
main ()
{
  local ();
  static S s;
  return 0;
}
