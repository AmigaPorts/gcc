/* { dg-do compile } */
/* { dg-options "-Os -m68060" } */

struct block96 { unsigned short v[48]; };
void copy96 (struct block96 *d, const struct block96 *s) { *d = *s; }

/* A dbra loop with its pointer and counter setup is shorter than the
   call to memcpy, which pushes and pops three arguments.  */
/* { dg-final { scan-assembler-not "memcpy" } } */
/* { dg-final { scan-assembler "dbra" } } */
