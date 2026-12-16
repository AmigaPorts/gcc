/* libgcc's soft-float compares called directly, so that they run on every
   multilib, those for the 68881 too, whose code compares inline.  */

/* { dg-do run } */
/* { dg-options "-O2 -mregparm" } */

typedef unsigned long u32;

/* Floats are in d0 and d1, doubles in d0/d1 and a0/a1, as two longs and two
   pointers would be.  The assembler needs quotes around the names.  */
#define SF(NAME) \
  extern long NAME##sf2 (u32, u32) __asm ("\"_d0d1@__" #NAME "sf2\"")
#define DF(NAME) \
  extern long NAME##df2 (u32, u32, void *, void *) \
    __asm ("\"_d0a0@__" #NAME "df2\"")

SF (eq); SF (le); SF (unord);
DF (eq); DF (le); DF (unord);

/* -1, 0 or 1 as x is less, equal or greater, 2 if unordered.  */
static const struct { u32 xh, xl, yh, yl; int order; } dv[] = {
  { 0x3ff00000, 0, 0x40000000, 0, -1 },
  { 0x40000000, 0, 0x3ff00000, 0, 1 },
  { 0x3ff00000, 0, 0x3ff00000, 0, 0 },
  { 0x3ff00000, 1, 0x3ff00000, 0xffffffff, -1 },
  { 0x00000000, 0, 0x80000000, 0, 0 },
  { 0xbff00000, 0, 0x3ff00000, 0, -1 },
  { 0x7ff80000, 0, 0x3ff00000, 0, 2 },
  { 0x3ff00000, 0, 0x7ff00000, 1, 2 },
};

static const struct { u32 x, y; int order; } fv[] = {
  { 0x3f800000, 0x40000000, -1 },
  { 0x40000000, 0x3f800000, 1 },
  { 0x3f800000, 0x3f800000, 0 },
  { 0x00000000, 0x80000000, 0 },
  { 0xbf800000, 0x3f800000, -1 },
  { 0x7fc00000, 0x3f800000, 2 },
  { 0x3f800000, 0x7f800001, 2 },
};

static void
check (long eq, long le, long unord, int order)
{
  if ((eq == 0) != (order == 0)
      || (le > 0) - (le < 0) != (order == 2 ? 1 : order)
      || (unord != 0) != (order == 2))
    __builtin_abort ();
}

int
main (void)
{
#define ARGS dv[i].xh, dv[i].xl, (void *) dv[i].yh, (void *) dv[i].yl
  for (unsigned i = 0; i < sizeof dv / sizeof *dv; i++)
    check (eqdf2 (ARGS), ledf2 (ARGS), unorddf2 (ARGS), dv[i].order);
  for (unsigned i = 0; i < sizeof fv / sizeof *fv; i++)
    check (eqsf2 (fv[i].x, fv[i].y), lesf2 (fv[i].x, fv[i].y),
	   unordsf2 (fv[i].x, fv[i].y), fv[i].order);
  return 0;
}
