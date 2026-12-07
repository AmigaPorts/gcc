// __far/__chip/__fast place a variable in the far/chip/fast section in C++
// too, as gcc.target/m68k/amigaos/far-attribute-struct.c for C, including
// namespace variables and static data members.  PR target/474.

// { dg-do compile { target c++11 } }
// { dg-options "-fbaserel -Os -Wall" }
// Each variable is in its section: gas ".section .bssfar", vasm
// "section .bss_far,bss", maybe followed by an alignment.
// { dg-final { scan-assembler {section \.bss_?far[^\n]*\n(?:\t[^\n]*\n)?_c1:} } }
// { dg-final { scan-assembler {section \.bss_?chip[^\n]*\n(?:\t[^\n]*\n)?_c3:} } }
// { dg-final { scan-assembler {section \.bss_?far[^\n]*\n(?:\t[^\n]*\n)?_v1:} } }
// { dg-final { scan-assembler {section \.bss_?far[^\n]*\n(?:\t[^\n]*\n)?_v2:} } }
// { dg-final { scan-assembler {section \.bss_?chip[^\n]*\n(?:\t[^\n]*\n)?_p1:} } }
// { dg-final { scan-assembler {section \.bss_?fast[^\n]*\n(?:\t[^\n]*\n)?_s1:} } }
// { dg-final { scan-assembler {section \.bss_?far[^\n]*\n(?:\t[^\n]*\n)?__ZN1N2n1E:} } }
// { dg-final { scan-assembler {section \.bss_?chip[^\n]*\n(?:\t[^\n]*\n)?__ZN1T2m1E:} } }
// { dg-final { scan-assembler {section \.bss_?far[^\n]*\n(?:\t[^\n]*\n)?_h1:} } }
// { dg-final { scan-assembler {section \.bss_?chip[^\n]*\n(?:\t[^\n]*\n)?__ZZ4hideiE2h1:} } }
// { dg-final { scan-assembler {section \.bss_?fast[^\n]*\n(?:\t[^\n]*\n)?__ZZ4hideiE2h2:} } }
// { dg-final { scan-assembler {section \.bss_?far[^\n]*\n(?:\t[^\n]*\n)?_e1:} } }
// Every variable that get reads is far, chip or fast, so it is addressed
// absolutely and never through the base register.
// { dg-final { scan-assembler-not "\\(a4\\)" } }

struct Screen { int a[21]; };

extern struct Screen __far c1;  // { dg-bogus "ignoring attributes applied to" }
struct Screen __far c1;         // { dg-bogus "ignoring attributes applied to" }
extern struct Screen __chip c3; // { dg-bogus "ignoring attributes applied to" }
struct Screen __chip c3;        // { dg-bogus "ignoring attributes applied to" }

__far struct Inline1 { int b[21]; } v1;
struct Inline2 { int b[21]; } v2 __far;

int * __chip p1;
[[gnu::fast]] int s1;

namespace N { int __far n1; }
struct T { static int __chip m1; };
int T::m1;

// A static local that hides a variable or parameter of the same name is a
// variable of its own, with its own section.
int __far h1;
int hide (int h2)
{
  static int __chip h1;
  {
    static int __fast h2;
    return h1 + h2;
  }
}

// An extern in an earlier function and the definition at namespace scope
// with the same attribute.
int ext ()
{
  extern int __far e1;
  return e1;
}
int __far e1;

int get ()
{
  return c1.a[3] + c3.a[3] + v1.b[3] + v2.b[3] + *p1 + s1 + N::n1 + T::m1;
}
