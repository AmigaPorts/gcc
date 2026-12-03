/* resident-data-run.c with newlib and -resident32, on a board for the
   68020 or later.  */

/* { dg-do run } */
/* { dg-skip-if "the 68000 has no -resident32" { *-*-* } { "*" } { "-m68020*" "-m68030" "-m68040" "-m68060" } } */
/* { dg-options "-O2 -resident32" } */

#include "resident-data-run.c"
