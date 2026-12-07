/* Diagnostics for __far/__chip/__fast where they do not place a variable.
   PR target/474.  */

/* { dg-do compile } */
/* { dg-options "-fbaserel -Os -Wall" } */

/* After the closing brace or right after the struct keyword the attribute
   belongs to the struct type, not to the variable.  This used to ICE.  */
struct Late { int b[21]; } __far c5;   /* { dg-warning "'far' attribute does not apply to types" } */
struct __far Late2 { int b[21]; } c7;  /* { dg-warning "'far' attribute does not apply to types" } */

/* After the first of two '*' it belongs to a pointer type.  */
int * __chip * pp;                     /* { dg-warning "'chip' attribute does not apply to types" } */

/* On a function it is only a warning (on a definition it used to be an
   error).  */
extern __far void f1 (void);           /* { dg-warning "'far' attribute only applies to data" } */
void __fast f2 (void) { }              /* { dg-warning "'fast' attribute only applies to data" } */

typedef __chip unsigned short CW;      /* { dg-error "'chip' attribute only applies to variables with static storage duration" } */

struct S { int __far x; };             /* { dg-error "'far' attribute only applies to variables with static storage duration" } */

int g1 (int __fast a) { return a; }    /* { dg-error "'fast' attribute only applies to variables with static storage duration" } */

/* A declaration gets one section.  */
int __far __chip k3;                   /* { dg-error "'chip' attribute conflicts with section '.datafar' of 'k3'" } */
int __near __far k4;                   /* { dg-error "'far' attribute conflicts with section '.data' of 'k4'" } */

int g2 (void)
{
  int __chip l = 0;                    /* { dg-error "'chip' attribute cannot be specified for local variables" } */
  return l + c5.b[3] + c7.b[3] + **pp;
}
