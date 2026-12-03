/* { dg-do compile } */
/* { dg-options "-O2 -m68020 -resident32" } */
/* -resident32 reaches the compiler: it defines __resident__ next to
   __baserel32__, and a __saveds function loads its a4 with
   ___restore_a4.  */

#ifndef __resident__
#error __resident__ is not defined
#endif

#ifndef __baserel32__
#error __baserel32__ is not defined
#endif

int g;

__saveds int hook (void)
{
  return g;
}

/* { dg-final { scan-assembler-times {jsr ___restore_a4} 1 } } */
