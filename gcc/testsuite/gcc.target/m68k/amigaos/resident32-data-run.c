/* resident-data-run.c with -resident32, on a board for the 68020 or
   later.  */

/* { dg-do run } */
/* { dg-skip-if "the 68000 has no -resident32" { *-*-* } { "*" } { "-m68020*" "-m68030" "-m68040" "-m68060" } } */
/* { dg-skip-if "the 68000 has no -resident32" { *-*-* } { "-m68000" } { "" } } */
/* { dg-options "-resident32" } */

#include "resident-data-run.c"
