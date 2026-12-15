/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fbaserel -fomit-frame-pointer" } */
/* Under -fbaserel, only a weak variable that may be undefined has an
   absolute address: others keep the shorter one relative to a4.  */

[[gnu::weak]] extern long external;
long get_external (void) { return external; }
/* { dg-final { scan-assembler {\tmove\.l _external,d0} } } */

[[gnu::weak]] long defined = 1;
long get_defined (void) { return defined; }
/* { dg-final { scan-assembler {\tmove\.l _defined:W\(a4\),d0} } } */

extern long strong;
long get_strong (void) { return strong; }
/* { dg-final { scan-assembler {\tmove\.l _strong:W\(a4\),d0} } } */
