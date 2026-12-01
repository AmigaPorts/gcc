/* libgcc's soft-float compares called directly, so that they run on every
   multilib, those for the 68881 too, whose code compares inline.  -lgcc
   comes before the C library, so the compares are libgcc's.  */

/* { dg-do run } */
/* { dg-skip-if "the 68000 has no -fbaserel32" { *-*-* } { "-m68000 -fbaserel32" "-m68000 -resident32" } { "" } } */
/* { dg-options "-O2 -lgcc" } */

extern void abort (void);

/* The libcall ABI: operands on the stack, a 32-bit result in d0.  */
#define CMP(name, type) extern long name (type, type) __attribute__ ((stkparm))

CMP (__eqdf2, double); CMP (__nedf2, double);
CMP (__ltdf2, double); CMP (__ledf2, double);
CMP (__gtdf2, double); CMP (__gedf2, double);
CMP (__cmpdf2, double);
CMP (__eqsf2, float); CMP (__nesf2, float);
CMP (__ltsf2, float); CMP (__lesf2, float);
CMP (__gtsf2, float); CMP (__gesf2, float);
CMP (__cmpsf2, float);

typedef unsigned long u32;
typedef unsigned long long u64;

static int
sign (long v)
{
  return (v > 0) - (v < 0);
}

static double
dfrom (u64 u)
{
  union { double d; u64 u; } v;
  v.u = u;
  return v.d;
}

static float
ffrom (u32 u)
{
  union { float f; u32 u; } v;
  v.u = u;
  return v.f;
}

/* -1, 0 or 1 as a is less, equal or greater, 2 if unordered.  */
static const struct { u64 a, b; int o; } dv[] = {
  { 0x3ff0000000000000ull, 0x4000000000000000ull, -1 },
  { 0x4000000000000000ull, 0x3ff0000000000000ull, 1 },
  { 0x3ff0000000000000ull, 0x3ff0000000000000ull, 0 },
  { 0x0000000000000000ull, 0x8000000000000000ull, 0 },
  { 0xbff0000000000000ull, 0x3ff0000000000000ull, -1 },
  { 0x7ff8000000000000ull, 0x3ff0000000000000ull, 2 },
  { 0x3ff0000000000000ull, 0x7ff0000000000001ull, 2 },
};

static const struct { u32 a, b; int o; } fv[] = {
  { 0x3f800000, 0x40000000, -1 },
  { 0x40000000, 0x3f800000, 1 },
  { 0x3f800000, 0x3f800000, 0 },
  { 0x00000000, 0x80000000, 0 },
  { 0xbf800000, 0x3f800000, -1 },
  { 0x7fc00000, 0x3f800000, 2 },
  { 0x3f800000, 0x7f800001, 2 },
};

int
main (void)
{
  for (unsigned i = 0; i < sizeof (dv) / sizeof (dv[0]); i++)
    {
      double a = dfrom (dv[i].a), b = dfrom (dv[i].b);
      int o = dv[i].o;

      if ((__eqdf2 (a, b) == 0) != (o == 0) || (__nedf2 (a, b) == 0) != (o == 0)
	  || sign (__ltdf2 (a, b)) != (o == 2 ? 1 : o)
	  || sign (__ledf2 (a, b)) != (o == 2 ? 1 : o)
	  || sign (__cmpdf2 (a, b)) != (o == 2 ? 1 : o)
	  || sign (__gtdf2 (a, b)) != (o == 2 ? -1 : o)
	  || sign (__gedf2 (a, b)) != (o == 2 ? -1 : o))
	abort ();
    }
  for (unsigned i = 0; i < sizeof (fv) / sizeof (fv[0]); i++)
    {
      float a = ffrom (fv[i].a), b = ffrom (fv[i].b);
      int o = fv[i].o;

      if ((__eqsf2 (a, b) == 0) != (o == 0) || (__nesf2 (a, b) == 0) != (o == 0)
	  || sign (__ltsf2 (a, b)) != (o == 2 ? 1 : o)
	  || sign (__lesf2 (a, b)) != (o == 2 ? 1 : o)
	  || sign (__cmpsf2 (a, b)) != (o == 2 ? 1 : o)
	  || sign (__gtsf2 (a, b)) != (o == 2 ? -1 : o)
	  || sign (__gesf2 (a, b)) != (o == 2 ? -1 : o))
	abort ();
    }
  return 0;
}
