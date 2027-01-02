/* PR rtl-optimization/129422 */
/* { dg-do compile } */
/* { dg-options "-O2 -m68060" } */

/* The same as pr129422.c with a scaled index.  The product must not be in the
   register of J.  */
/* { dg-final { scan-assembler {move\.l %?d[0-7],\(%?a[0-7],%?d[0-7]\.l\*4\)} } } */
/* { dg-final { scan-assembler-not {move\.l %?(d[0-7]),\(%?a[0-7],%?\1\.l\*4\)} } } */

void
f (long *p, long j)
{
  j &= 31;
  p[j] = j * 100;
}
