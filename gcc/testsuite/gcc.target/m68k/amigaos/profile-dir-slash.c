/* { dg-do compile } */
/* { dg-options "-O2 -fprofile-generate=PROGDIR:prof/" } */

/* A -fprofile-generate directory that ends in '/'.  "PROGDIR:prof//x.gcda"
   would name the parent of PROGDIR:prof, so no second separator follows.  */

int
f (int x)
{
  return x ? x * 3 : 1;
}

/* { dg-final { scan-assembler "PROGDIR:prof/" } } */
/* { dg-final { scan-assembler-not "PROGDIR:prof//" } } */
