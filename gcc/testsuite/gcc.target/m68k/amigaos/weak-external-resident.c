/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -resident -fomit-frame-pointer" } */
/* Only a4 reaches the data of a resident program's instance, so a weak
   external variable is addressed like any other.  */

[[gnu::weak]] extern long external;
long get_external (void) { return external; }
/* { dg-final { scan-assembler {\tmove\.l _external:W\(a4\),d0} } } */
