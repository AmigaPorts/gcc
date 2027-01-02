/* { dg-do run } */
/* { dg-require-effective-target lto } */
/* { dg-skip-if "-mregparm has the same problem" { *-*-* } { "-mregparm*" "-msasregparm" } } */
/* { dg-options "-O2 -flto -flto-partition=max" } */

/* As local-regparm-union.c, with the caller and the function in different
   partitions.  */

#include "local-regparm-union.c"
