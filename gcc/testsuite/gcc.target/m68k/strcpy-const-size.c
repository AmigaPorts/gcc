/* When optimizing for size, strcpy of a constant string is a block copy
   up to 255 characters, as when optimizing for speed: the m68k copies a
   constant block inline at -Os too.  A longer string stays a call.  */
/* { dg-do compile } */
/* { dg-options "-m68030 -Os -fomit-frame-pointer" } */

#define S10 "0123456789"
#define S50 S10 S10 S10 S10 S10
#define S300 S50 S50 S50 S50 S50 S50

void
copy30 (char *d)
{
  __builtin_strcpy (d, "DHRYSTONE PROGRAM, 1ST STRING");
}

void
copy300 (char *d)
{
  __builtin_strcpy (d, S300);
}

/* { dg-final { scan-assembler-times "jsr _strcpy" 1 } } */
/* { dg-final { scan-assembler-not "memcpy" } } */
/* { dg-final { scan-assembler-times {move\.l \(a[0-7]\)\+,\(a[0-7]\)\+} 7 } } */
