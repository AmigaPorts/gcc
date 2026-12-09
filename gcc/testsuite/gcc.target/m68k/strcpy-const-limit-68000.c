/* The limit of the inline strcpy of a constant, 256 bytes with the
   terminator, is what a byte loop of 64 iterations of four moves copies
   on the 68000, where a string has no alignment.  A string of 255
   characters is that loop; one character more and it is a call.  */
/* { dg-do compile } */
/* { dg-options "-m68000 -Os -fomit-frame-pointer" } */

#define S5 "01234"
#define S50 S5 S5 S5 S5 S5 S5 S5 S5 S5 S5
#define S250 S50 S50 S50 S50 S50

void
copy255 (char *d)
{
  __builtin_strcpy (d, S250 S5);
}

void
copy256 (char *d)
{
  __builtin_strcpy (d, S250 S5 "x");
}

/* { dg-final { scan-assembler-times "jsr _strcpy" 1 } } */
/* { dg-final { scan-assembler-not "memcpy" } } */
/* { dg-final { scan-assembler "moveq #63,d0" } } */
/* { dg-final { scan-assembler-times {move\.b \(a[0-7]\)\+,\(a[0-7]\)\+} 4 } } */
