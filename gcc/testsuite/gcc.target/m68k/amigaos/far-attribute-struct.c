/* __far/__chip/__fast on a variable of a predefined struct type must not
   warn "ignoring attributes applied to 'struct S' after definition" (the
   attribute applies to the object, which is still placed in the far/chip/
   fast section), and defining the struct in the same declaration as the
   variable must not ICE.  PR target/474.  */

/* { dg-do compile } */
/* { dg-options "-fbaserel -Os -Wall" } */
/* gas gets ".section .bssfar", vasm "section .bss_far,bss".  */
/* { dg-final { scan-assembler "section \\.bss_?far" } } */
/* { dg-final { scan-assembler "section \\.bss_?chip" } } */
/* { dg-final { scan-assembler "section \\.bss_?fast" } } */

struct Screen { int a[21]; };          /* predefined tag, as <intuition/screens.h> */

extern struct Screen __far c1;  /* { dg-bogus "ignoring attributes applied to" } */
struct Screen __far c1;         /* { dg-bogus "ignoring attributes applied to" } */
extern __far struct Screen c2;  /* { dg-bogus "ignoring attributes applied to" } */
__far struct Screen c2;         /* { dg-bogus "ignoring attributes applied to" } */

extern struct Screen __chip c3; /* { dg-bogus "ignoring attributes applied to" } */
struct Screen __chip c3;        /* { dg-bogus "ignoring attributes applied to" } */
extern struct Screen __fast c4; /* { dg-bogus "ignoring attributes applied to" } */
struct Screen __fast c4;        /* { dg-bogus "ignoring attributes applied to" } */

extern int __far c6[21];
int __far c6[21];

int get(void) { return c1.a[3] + c2.a[3] + c3.a[3] + c4.a[3] + c6[3]; }
