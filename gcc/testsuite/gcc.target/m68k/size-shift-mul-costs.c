/* When optimizing for size, a shift, a multiply and a divide have a
   cost.  At 0, ivopts kept one counter for the two loops and multiplied
   it by -4 for the address of v[i], and the index i * 5 was a muls.l
   by 20.  */
/* { dg-do compile } */
/* { dg-options "-m68030 -Os -fomit-frame-pointer" } */

extern void use (unsigned long);

void
loops (const volatile unsigned long *v, unsigned long count,
       unsigned long reps)
{
  unsigned long r, i;

  for (r = 0; r < reps; r++)
    for (i = 0; i < count; i++)
      use (v[i]);
}

int
index5 (int *p, int i)
{
  return p[i * 5];
}

/* { dg-final { scan-assembler-not "muls" } } */
