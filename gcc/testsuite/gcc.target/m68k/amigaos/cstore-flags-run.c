/* { dg-do run } */
/* { dg-require-effective-target m68020_runtime } */
/* { dg-options "-O2 -m68020" } */

/* A1 dies in the comparison, so the result of 1 <= A1 can get its register.
   The branch on that result must not use the flags of the comparison.  */

struct arg { unsigned char h; };

unsigned char u8[4];
signed char s8[16];
int s32[16];
unsigned int g1, g2 = 152;
volatile unsigned int vol;

__attribute__ ((noipa)) unsigned char
f (unsigned long long a0, signed char a1, struct arg a2)
{
  unsigned int acc = (unsigned int) a1 << 25;
  signed char *p1 = s8;
  unsigned char *p2 = u8;
  int *p3 = s32;
  int n4 = 1 + (g1 & 5);
  for (; n4; n4--, p1 += 2, p3++)
    {
      unsigned short n6 = (1 + g2) & 5;
      while (n6--)
	{
	  *p2 -= 4;
	  if (p3[2])
	    break;
	}
      if (a0)
	a0 &= a2.h;
      p3[2] -= ~a2.h;
      p1[2] &= (1 <= a1) * a2.h;
    }
  a1 &= vol + s8[9];
  acc &= ((a0 >> 6) * 3 * a1 - vol) >> 4;
  return acc >= a2.h ? 1 : a0;
}

int
main (void)
{
  struct arg five = { 5 };
  s8[2] = s8[9] = 1;
  f (1, -104, five);
  if (s8[2] != 0)
    __builtin_abort ();
  s8[2] = 1;
  f (1, 104, five);
  if (s8[2] != 1)
    __builtin_abort ();
  return 0;
}
