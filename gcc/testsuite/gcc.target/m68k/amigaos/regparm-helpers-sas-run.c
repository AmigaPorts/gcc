/* { dg-do run } */
/* { dg-additional-options "-msasregparm" } */
/* The helpers take their arguments in the same registers with
   -msasregparm, which would leave the second 64-bit one on the stack.  */

#include "regparm-helpers-run.c"
