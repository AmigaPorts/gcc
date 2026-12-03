/* { dg-do run } */
/* { dg-require-effective-target amigaos_gthreads } */
/* { dg-options "-resident" } */
/* gthread-resident-run.c with newlib, which amigaos.exp puts in place of
   the board's runtime.  */
#include "gthread-resident-run.c"
