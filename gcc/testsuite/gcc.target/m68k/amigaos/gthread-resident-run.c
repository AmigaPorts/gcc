/* { dg-do run } */
/* { dg-require-effective-target amigaos_gthreads } */
/* { dg-options "-resident" } */
/* In a pure program, ___restore_a4 loads a4 from the task's tc_TrapData,
   so a __saveds function in a thread finds the program's data only if the
   thread start put the a4 there too.  gthread-resident-newlib-run.c runs it
   with newlib.  */

#include <exec/execbase.h>
#include <proto/exec.h>
#include "../../../../../libgcc/gthr-amigaos.h"

extern void abort (void);

int g = 42;

__saveds __attribute__ ((noinline)) int hook (void)
{
  return g;
}

static void *
thread (void *arg)
{
  (void) arg;
  return (void *) (long) hook ();
}

int
main (void)
{
  __gthread_t t;
  void *r = 0;

  if (__gthread_create (&t, thread, 0) != 0)
    abort ();
  if (__gthread_join (t, &r) != 0)
    abort ();
  if ((long) r != 42)
    abort ();
  return 0;
}
