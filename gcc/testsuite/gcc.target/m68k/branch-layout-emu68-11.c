/* { dg-do compile } */
/* { dg-options "-O2 -mbranch-layout=emu68" } */

/* dbra is translated as taken at any distance: a long loop that ends
   with dbra stays as it is.  */

extern volatile int v[32];

#define STORE4(I) v[I] = x; v[I + 1] = x; v[I + 2] = x; v[I + 3] = x

void
count_loop (int *p, unsigned short n)
{
  do
    {
      int x = *p++;
      STORE4 (0);
      STORE4 (4);
      STORE4 (8);
      STORE4 (12);
      STORE4 (16);
      STORE4 (20);
      STORE4 (24);
      STORE4 (28);
    }
  while (n-- != 0);
}

/* { dg-final { scan-assembler {\tdbra} } } */
/* { dg-final { scan-assembler-not {\tjra} } } */
