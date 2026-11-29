/* { dg-do compile } */
/* { dg-options "-O2 -m68020" } */

/* Without -mbranch-layout=emu68 the branch after dbra goes to the loop.  */

unsigned int
sum (unsigned char *p, unsigned int n)
{
  unsigned int s = 0;
  do
    s += *p++;
  while (n-- != 0);
  return s;
}

/* { dg-final { scan-assembler {\tdbra %?d[0-7],(\.?L[0-9]+)\n\tclr.w %?d[0-7]\n\tsubq.l #1,%?d[0-7]\n\tjcc \1\n} } } */
/* { dg-final { scan-assembler-not {\tjra} } } */
