/* A load through a pointer that steps backwards uses -(An) on the 68040,
   as on the other CPUs.  IDX_MEM_PREDEC_EXTRA was above the cost of
   subq there, and auto-inc-dec kept subq.l and (An).  */
/* { dg-do compile } */
/* { dg-options "-m68040 -O2 -fomit-frame-pointer" } */

unsigned
sum_words (unsigned short *p, unsigned n)
{
  unsigned s = 0;

  do
    s += *--p;
  while (--n);
  return s;
}

int
sum_longs (int *p, unsigned n)
{
  int s = 0;

  do
    s += *--p;
  while (--n);
  return s;
}

/* { dg-final { scan-assembler-times {-\(a[0-7]\)} 2 } } */
/* { dg-final { scan-assembler-not {subq\.l #[24],a[0-7]} } } */
