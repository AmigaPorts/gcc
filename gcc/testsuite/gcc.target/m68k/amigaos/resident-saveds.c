/* { dg-do compile } */
/* { dg-options "-O2 -resident" } */
/* -resident reaches the compiler: it defines __resident__ next to
   __baserel__, and a __saveds function loads its a4 with ___restore_a4,
   which a resident program's startup code provides.  */

#ifndef __resident__
#error __resident__ is not defined
#endif

#ifndef __baserel__
#error __baserel__ is not defined
#endif

int g;

__saveds int hook (void)
{
  return g;
}

/* { dg-final { scan-assembler-times {jsr ___restore_a4} 1 } } */
