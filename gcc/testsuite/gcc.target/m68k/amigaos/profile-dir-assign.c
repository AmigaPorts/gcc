/* { dg-do compile } */
/* { dg-options "-O2 -fprofile-generate=PROGDIR:" } */

/* A -fprofile-generate directory that is an assign or a device ends in ':'.
   "PROGDIR:/x.gcda" would name the parent of PROGDIR:, so the data file
   name follows the ':' directly.  How the build host's path is mangled after
   it depends on the host, so only the separator is checked.  */

int
f (int x)
{
  return x ? x * 3 : 1;
}

/* { dg-final { scan-assembler "PROGDIR:" } } */
/* { dg-final { scan-assembler-not "PROGDIR:/" } } */
