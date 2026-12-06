/* Diagnostics for __far/__chip/__fast where they do not place a variable.
   PR target/474.  */

/* { dg-do compile } */
/* { dg-options "-fbaserel -Os -Wall" } */

/* After the closing brace the attribute belongs to the struct type, not to
   the variable; this used to ICE, then silently left c5 near.  */
struct Late { int b[21]; } __far c5;   /* { dg-warning "'far' attribute ignored on type 'struct Late'" } */
/* { dg-message "applies only to variables" "" { target *-*-* } .-1 } */

/* After '*' it belongs to the pointer type.  */
int * __chip p1;                       /* { dg-warning "'chip' attribute ignored on type" } */
/* { dg-message "applies only to variables" "" { target *-*-* } .-1 } */

/* On a function it is only a warning, as it has always been.  */
extern __far void f1 (void);           /* { dg-warning "'far' attribute only applies to data" } */
void __fast f2 (void) { }              /* { dg-warning "'fast' attribute only applies to data" } */

typedef __chip unsigned short CW;      /* { dg-error "'chip' attribute can only be specified for variables" } */

struct S { int __far x; };             /* { dg-error "'far' attribute can only be specified for variables" } */

int g1 (int __fast a) { return a; }    /* { dg-error "'fast' attribute can only be specified for variables" } */

int g2 (void)
{
  int __chip l = 0;                    /* { dg-error "'chip' attribute cannot be specified for local variables" } */
  return l + c5.b[3] + *p1;
}
