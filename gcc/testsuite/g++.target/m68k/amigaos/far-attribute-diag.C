// Diagnostics for __far/__chip/__fast where they do not place a variable,
// in C++, as gcc.target/m68k/amigaos/far-attribute-diag.c for C.
// PR target/474.

// { dg-do compile }
// { dg-options "-fbaserel -Os -Wall" }

struct Late { int b[21]; } __far c5;   // { dg-warning "'far' attribute does not apply to types" }
int * __chip * pp;                     // { dg-warning "'chip' attribute does not apply to types" }

// On a function it is only a warning (on a definition it used to be an
// error).
extern __far void f1 (void);           // { dg-warning "'far' attribute only applies to data" }
void __fast f2 (void) { }              // { dg-warning "'fast' attribute only applies to data" }

typedef __chip unsigned short CW;      // { dg-error "'chip' attribute only applies to variables with static storage duration" }
struct S { int __far x; };             // { dg-error "'far' attribute only applies to variables with static storage duration" }
int g1 (int __fast a) { return a; }    // { dg-error "'fast' attribute only applies to variables with static storage duration" }

// A declaration gets one section.
int __far __chip k3;                   // { dg-error "'chip' attribute conflicts with section '.datafar' of 'k3'" }
int __near __far k4;                   // { dg-error "'far' attribute conflicts with section '.data' of 'k4'" }

int g2 ()
{
  int __chip l = 0;                    // { dg-error "'chip' attribute cannot be specified for local variables" }
  return l + c5.b[3] + **pp;
}
