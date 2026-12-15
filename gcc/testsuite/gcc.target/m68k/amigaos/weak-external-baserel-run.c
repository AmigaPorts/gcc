/* { dg-do run } */
/* { dg-additional-options "-fbaserel" } */
/* { dg-additional-sources "weak-external-lib.c" } */
/* { dg-skip-if "only a4 reaches the data of a resident program" { *-*-* } { "-resident*" } } */
/* An address relative to a4 can't be 0.  */

#include "weak-external-run.c"
