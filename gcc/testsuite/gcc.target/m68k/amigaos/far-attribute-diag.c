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

/* On a function it is only a warning, as it has always been.  */
extern __far void f1 (void);           /* { dg-warning "'far' attribute only applies to data" } */
void __fast f2 (void) { }              /* { dg-warning "'fast' attribute only applies to data" } */

typedef __chip unsigned short CW;      /* { dg-error "'chip' attribute can only be specified for variables" } */

struct S { int __far x; };             /* { dg-error "'far' attribute can only be specified for variables" } */

int g1 (int __fast a) { return a; }    /* { dg-error "'fast' attribute can only be specified for variables" } */

/* A variable gets one section.  */
extern int __far k1;
int __chip k1;                         /* { dg-error "'chip' attribute conflicts with previous declaration" } */
extern int __near k2;
int __fast k2;                         /* { dg-error "'fast' attribute conflicts with previous declaration" } */
int __far __chip k3;                   /* { dg-error "'chip' attribute conflicts with previous declaration" } */
int __far k4;
int g3 (void)
{
  extern int __chip k4;                /* { dg-error "'chip' attribute conflicts with previous declaration" } */
  return k4;
}

/* The first declaration at file scope finds the extern of an earlier
   function in the external scope: the same variable.  */
int g4 (void)
{
  extern int __far k6;
  return k6;
}
int __chip k6;                         /* { dg-error "'chip' attribute conflicts with previous declaration" } */

/* A function of the same name is not a previous declaration of the
   variable: only the front end's error, no conflict of sections.  */
void k5 (void) __attribute__((section (".text.k5")));
int __far k5;                          /* { dg-error "redeclared as different kind of symbol" } */

int g2 (void)
{
  int __chip l = 0;                    /* { dg-error "'chip' attribute cannot be specified for local variables" } */
  return l + c5.b[3] + c7.b[3] + **pp;
}
