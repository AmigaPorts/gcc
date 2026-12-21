/* { dg-do compile } */
/* { dg-options "-O2 -m68020-60" } */
/* The shared tune has the same 64-byte limit as the 68060.  */
#include "opt-move-offsets-limit.c"

/* { dg-final { scan-assembler-times "memmove" 1 } } */
