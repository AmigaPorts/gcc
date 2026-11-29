/* { dg-do compile } */
/* { dg-options "-O2 -m68020 -mbranch-layout=emu68" } */

/* The branch after dbra that handles a count of more than 65536 is taken
   once in 65536 iterations, but it goes a short distance backward and the
   translator takes it for taken.  It goes forward to a jump.  */

unsigned int
sum (unsigned char *p, unsigned int n)
{
  unsigned int s = 0;
  do
    s += *p++;
  while (n-- != 0);
  return s;
}

/* { dg-final { scan-assembler {\tdbra %?d[0-7],(\.?L[0-9]+)\n\tclr.w %?d[0-7]\n\tsubq.l #1,%?d[0-7]\n\tjcc (\.?L[0-9]+)\n\tjra (\.?L[0-9]+)\n\2:\n\tjra \1\n\3:\n} } } */
