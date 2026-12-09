/* At -Oz strcpy of a constant string stays a call: from the 68020 on the
   inline copy of this string is 24 bytes where the call is 16.  */
/* { dg-do compile } */
/* { dg-options "-m68030 -Oz -fomit-frame-pointer" } */

void
copy30 (char *d)
{
  __builtin_strcpy (d, "DHRYSTONE PROGRAM, 1ST STRING");
}

/* { dg-final { scan-assembler-times "jsr _strcpy" 1 } } */
/* { dg-final { scan-assembler-not "memcpy" } } */
/* { dg-final { scan-assembler-not {move\.l \(a[0-7]\)\+,\(a[0-7]\)\+} } } */
