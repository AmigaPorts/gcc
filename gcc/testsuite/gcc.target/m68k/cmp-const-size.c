/* From the 68020 on, a comparison with a constant of 4 or 8 bytes is one
   or two cmp.l at any address, also when optimizing for size, and not a
   call to memcmp.  */
/* { dg-do compile } */
/* { dg-options "-m68030 -Os -fomit-frame-pointer" } */

int
eq4 (const char *p)
{
  return __builtin_memcmp (p, "abcd", 4) == 0;
}

int
eq8 (const char *p)
{
  return __builtin_memcmp (p, "hello wo", 8) == 0;
}

/* { dg-final { scan-assembler-not "memcmp" } } */
/* { dg-final { scan-assembler-times "cmp\\.l #" 3 } } */
/* { dg-final { scan-assembler-not "cmp\\.b" } } */
