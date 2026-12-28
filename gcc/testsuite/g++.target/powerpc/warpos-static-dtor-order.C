// { dg-do compile { target powerpc-*-warpos* } }
// { dg-options "-O2" }

// Static objects are destroyed in the reverse order of their construction.
// The WarpOS startup code runs .dtors before the atexit functions, so the
// destructor of a global object must be registered with atexit as well.

struct S
{
  S ();
  ~S ();
};

S global;

void
f ()
{
  static S local;
}

// { dg-final { scan-assembler-not {\.dtors} } }
// { dg-final { scan-assembler-not {__dso_handle} } }
// { dg-final { scan-assembler-times {\matexit\M} 2 } }
