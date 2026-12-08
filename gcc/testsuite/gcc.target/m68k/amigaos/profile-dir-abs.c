/* { dg-do compile } */
/* { dg-options "-O2 -fprofile-generate=RAM:prof -dumpdir /gcc-profile-abs/" } */

/* An object with an absolute path on the build host, as most build systems
   name it.  "RAM:prof//gcc-profile-abs/x.gcda" would name a directory in the
   parent of RAM:prof, so the host path follows the directory without its
   leading separator.  */

int
f (int x)
{
  return x ? x * 3 : 1;
}

/* { dg-final { scan-assembler "RAM:prof/gcc-profile-abs/" } } */
/* { dg-final { scan-assembler-not "RAM:prof//" } } */
