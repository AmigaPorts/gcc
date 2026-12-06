/* __far/__chip/__fast place a variable in the far/chip/fast section
   wherever they apply to the declaration, like the section attribute
   behind __near.  On a variable of a predefined struct type they must not
   warn "ignoring attributes applied to 'struct S' after definition".
   PR target/474.  */

/* { dg-do compile } */
/* { dg-options "-fbaserel -Os -Wall" } */
/* gas gets ".section .bssfar", vasm "section .bss_far,bss".  */
/* { dg-final { scan-assembler "section \\.bss_?far" } } */
/* { dg-final { scan-assembler "section \\.bss_?chip" } } */
/* { dg-final { scan-assembler "section \\.bss_?fast" } } */
/* Every variable that get reads is far, chip or fast, so it is addressed
   absolutely and never through the base register.  */
/* { dg-final { scan-assembler-not "\\(a4\\)" } } */

struct Screen { int a[21]; };          /* predefined tag, as <intuition/screens.h> */

extern struct Screen __far c1;  /* { dg-bogus "ignoring attributes applied to" } */
struct Screen __far c1;         /* { dg-bogus "ignoring attributes applied to" } */
extern __far struct Screen c2;  /* { dg-bogus "ignoring attributes applied to" } */
__far struct Screen c2;         /* { dg-bogus "ignoring attributes applied to" } */

extern struct Screen __chip c3; /* { dg-bogus "ignoring attributes applied to" } */
struct Screen __chip c3;        /* { dg-bogus "ignoring attributes applied to" } */
extern struct Screen __fast c4; /* { dg-bogus "ignoring attributes applied to" } */
struct Screen __fast c4;        /* { dg-bogus "ignoring attributes applied to" } */

/* With a struct definition: before the struct keyword or after the
   variable name.  */
__far struct Inline1 { int b[21]; } v1;
struct Inline2 { int b[21]; } v2 __far;

extern int __far c6[21];
int __far c6[21];

/* After the '*' the attribute is handed on to the declaration, as for
   __near.  */
int * __chip p1;
char * __far a1[10];
void (* __fast fp)(void);

[[gnu::far]] int s1;

/* A static local that hides a variable, parameter, enumerator or local of
   the same name is a variable of its own: no conflict with its section.  */
int __far h1;
enum { h3 };
int hide (int h2)
{
  static int __chip h1;
  int h4 = h2;
  int r = h1 + h4;
  {
    static int __fast h2;
    static int __far h3;
    static int __chip h4;
    r += h2 + h3 + h4;
  }
  return r;
}

/* An extern in an earlier function is the same variable as the first
   declaration at file scope, which keeps its section, also without the
   attribute.  */
int ext (void)
{
  extern int __far e1;
  extern int __far e2;
  return e1 + e2;
}
int __far e1;
int e2;

int get(void)
{
  static int __chip s2;
  fp ();
  return c1.a[3] + c2.a[3] + c3.a[3] + c4.a[3] + v1.b[3] + v2.b[3] + c6[3]
	 + *p1 + *a1[3] + s1 + s2;
}
