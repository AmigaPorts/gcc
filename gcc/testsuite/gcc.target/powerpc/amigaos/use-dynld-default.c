/* Even a C executable needs a thread backend for the shared unwinder.  */
/* { dg-do link } */
/* { dg-options "-Os -fPIC -use-dynld" } */

#include "hello-run.c"
