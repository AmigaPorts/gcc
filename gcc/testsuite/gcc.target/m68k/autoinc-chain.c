/* On the 68000, (An)+ is cheaper than d16(An), and the cost tables price
   it so (IDX_MEM_REG below IDX_MEM_PLUS_REG_DISP).  Accesses at
   consecutive offsets from one pointer, followed by one increment of the
   pointer, must become a chain of post-increment accesses.  In
   copy3_tail, the loop also keeps copies of the old pointers for the code
   after it.  */
/* { dg-do compile } */
/* { dg-options "-O2 -m68000" } */

void
copy3 (unsigned char *d, const unsigned char *s, unsigned int len)
{
  do
    {
      *d++ = *s++;
      *d++ = *s++;
      *d++ = *s++;
      len -= 3;
    }
  while (len > 2);
}

unsigned char *
copy3_tail (unsigned char *d, unsigned int dist, unsigned int len)
{
  const unsigned char *s = d - dist;
  do
    {
      *d++ = *s++;
      *d++ = *s++;
      *d++ = *s++;
      len -= 3;
    }
  while (len > 2);
  if (len)
    {
      *d++ = *s++;
      if (len > 1)
	*d++ = *s++;
    }
  return d;
}

#define DO1(i) { a += buf[i]; b += a; }
#define DO2(i) DO1 (i) DO1 (i + 1)
#define DO4(i) DO2 (i) DO2 (i + 2)
#define DO8(i) DO4 (i) DO4 (i + 4)
#define DO16 DO8 (0) DO8 (8)

unsigned long
sum16 (const unsigned char *buf, unsigned int n, unsigned long a)
{
  unsigned long b = 0;
  do
    {
      DO16;
      buf += 16;
    }
  while (--n);
  return a ^ b;
}

/* { dg-final { scan-assembler-times "move\\.b \\(a\[0-7\]\\)\\+,\\(a\[0-7\]\\)\\+" 6 } } */
/* { dg-final { scan-assembler-not "addq\\.l #3,a" } } */
/* { dg-final { scan-assembler-not "move\\.b -1\\(a" } } */
/* { dg-final { scan-assembler-not "move\\.b \[0-9\]+\\(a\[0-7\]\\),d" } } */
/* { dg-final { scan-assembler-not "lea \\(16,a\[0-7\]\\)" } } */
