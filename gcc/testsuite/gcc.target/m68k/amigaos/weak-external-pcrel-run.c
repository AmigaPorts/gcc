/* { dg-do run } */
/* { dg-additional-options "-mpcrel" } */
/* { dg-additional-sources "weak-external-lib.c" } */
/* { dg-skip-if "-mpcrel excludes them" { *-*-* } { "-fbaserel*" "-resident*" } } */
/* { dg-skip-if "the definitions join this unit, out of -mpcrel's reach" { *-*-* } { "-flto" } } */
/* An address relative to the PC can't be 0.  */

#include "weak-external-run.c"
