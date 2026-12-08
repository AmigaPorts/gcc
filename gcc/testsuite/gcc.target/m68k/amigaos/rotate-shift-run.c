/* Every rotate of a long by a constant, both ways, the shifts left and the
   shift left of a word and a byte by 1, against a rotate bit by bit.  On
   the 68000 the rotates by 9 to 15 and 17 to 23 use swap.  */
/* { dg-do run } */
/* { dg-options "-O2 -fomit-frame-pointer" } */

extern void abort (void);
#define NI __attribute__ ((noipa))
#define ROL(n) NI unsigned long rol##n (unsigned long x) { return (x << n) | (x >> (32 - n)); }
#define ROR(n) NI unsigned long ror##n (unsigned long x) { return (x >> n) | (x << (32 - n)); }
#define SHL(n) NI unsigned long shl##n (unsigned long x) { return x << n; }
#define ALL(M) M(1) M(2) M(7) M(8) M(9) M(10) M(11) M(12) M(13) M(14) M(15) M(16) M(17) M(18) M(19) M(20) M(21) M(22) M(23) M(24) M(25) M(31)
ALL(ROL) ALL(ROR) ALL(SHL)
NI unsigned short shw1 (unsigned short x) { return x << 1; }
NI unsigned char shb1 (unsigned char x) { return x << 1; }
NI unsigned long refrol (unsigned long x, int n) { unsigned long r = x; while (n--) r = (r << 1) | (r >> 31); return r; }
volatile unsigned long vals[] = { 0x12345678, 0x80000001, 0xdeadbeef, 0xffffffff, 0x0000ffff, 0x00010000, 0xa5a55a5a };
#define CROL(n) if (rol##n (x) != refrol (x, n)) abort ();
#define CROR(n) if (ror##n (x) != refrol (x, 32 - n)) abort ();
#define CSHL(n) { unsigned long r = x; int k = n; while (k--) r += r; if (shl##n (x) != r) abort (); }
int main (void)
{
  for (unsigned i = 0; i < sizeof vals / sizeof vals[0]; i++)
    {
      unsigned long x = vals[i];
      ALL(CROL) ALL(CROR) ALL(CSHL)
      if (shw1 (x) != (unsigned short) (x + x)) abort ();
      if (shb1 (x) != (unsigned char) (x + x)) abort ();
    }
  return 0;
}
