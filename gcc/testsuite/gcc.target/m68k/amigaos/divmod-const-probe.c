/* divmod_candidate_p expands the division by a constant to see whether it
   is a library call, and discards the expansion.  The probe must not
   change how the remainder expands later: expand_divmod remembers the
   constant of the last division and then expects to compute the remainder
   from that quotient, which this function does not have.  */
/* { dg-do compile } */
/* { dg-options "-O2 -m68020" } */

unsigned short
r (unsigned short x)
{
  return x % 10;
}

/* { dg-final { scan-assembler "divu\\.w" } } */
/* { dg-final { scan-assembler-not "mulu" } } */
