/* { dg-do compile } */
/* { dg-options "-O2 -m68020" } */

/* Without -mbranch-layout=emu68 the borrow branch after dbcc goes to the
   loop.  */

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

/* { dg-final { scan-assembler {\tdbeq %?d[0-7],(\.?L[0-9]+)\n\tjeq \.?L[0-9]+\n\tclr.w %?d[0-7]\n\tsubq.l #1,%?d[0-7]\n\tjcc \1\n} } } */
/* { dg-final { scan-assembler-not {\tjra} } } */
