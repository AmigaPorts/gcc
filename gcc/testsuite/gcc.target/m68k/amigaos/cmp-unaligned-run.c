/* Comparisons with a constant and with a second block at every alignment
   of the pointers.  From the 68020 on these are long compares at odd
   addresses.  */
/* { dg-do run } */
/* { dg-options "-O2 -fomit-frame-pointer" } */

extern void abort (void);
#define NI __attribute__ ((noipa))

NI int eq4 (const char *p) { return __builtin_memcmp (p, "abcd", 4) == 0; }
NI int eq8 (const char *p) { return __builtin_memcmp (p, "hello wo", 8) == 0; }
NI int eq7 (const char *p) { return __builtin_memcmp (p, "hello w", 7) == 0; }
NI int eqm (const char *p, const char *q) { return __builtin_memcmp (p, q, 8) == 0; }
NI void set6 (char *p) { __builtin_memcpy (p, "ABCDEF", 6); }

char buf[40], buf2[40];

int
main (void)
{
  for (int o = 0; o < 4; o++)
    {
      char *p = buf + 1 + o;
      __builtin_memcpy (p, "hello world", 12);
      if (!eq8 (p) || !eq7 (p) || eq4 (p))
	abort ();
      p[7] = 'x';
      if (eq8 (p) || !eq7 (p))
	abort ();
      p[0] = 'H';
      if (eq7 (p))
	abort ();
      __builtin_memcpy (p, "abcd", 4);
      if (!eq4 (p))
	abort ();
      p[3] = 'e';
      if (eq4 (p))
	abort ();
      for (int q = 0; q < 4; q++)
	{
	  char *r = buf2 + 2 + q;
	  __builtin_memcpy (r, p, 8);
	  if (!eqm (p, r))
	    abort ();
	  r[5] ^= 1;
	  if (eqm (p, r))
	    abort ();
	}
      set6 (p);
      if (p[0] != 'A' || p[5] != 'F' || p[6] != (char) 119 || p[7] != (char) 120)
	abort ();
    }
  return 0;
}
