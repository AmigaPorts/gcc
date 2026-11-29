/* { dg-do compile } */
/* { dg-options "-O2 -m68020 -mbranch-layout=emu68" } */

/* The borrow branch after dbcc on a 32-bit counter goes forward to a
   jump, as it does after dbra.  */

unsigned int
find (const short *p, unsigned int n, short k)
{
  const short *q = p;
  do
    if (*q++ == k)
      break;
  while (n-- != 0);
  return q - p;
}

/* { dg-final { scan-assembler {\tdbeq %?d[0-7],(\.?L[0-9]+)\n\tjeq \.?L[0-9]+\n\tclr.w %?d[0-7]\n\tsubq.l #1,%?d[0-7]\n\tjcc (\.?L[0-9]+)\n\tjra (\.?L[0-9]+)\n\2:\n\tjra \1\n\3:\n} } } */
