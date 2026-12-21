/* { dg-do run } */
/* The caller of a saveallregs function keeps values in the registers that
   the function restores, and only in those.  Each function overwrites
   d0-d7/a0-a3 and, with an FPU, fp0-fp7, and so does a function it calls.  */

extern void abort (void);

__attribute__ ((used, externally_visible)) unsigned long junk[13] = {
  ~0UL, ~1UL, ~2UL, ~3UL, ~4UL, ~5UL, ~6UL, ~7UL, ~8UL, ~9UL, ~10UL, ~11UL, ~12UL
};

#ifdef __HAVE_68881__
#define CLOBBER_FP							\
  __asm__ volatile ("fmovem.x _fp_junk,%%fp0-%%fp7"			\
		    ::: "fp0", "fp1", "fp2", "fp3", "fp4", "fp5",	\
		      "fp6", "fp7")
__attribute__ ((used, externally_visible)) long double fp_junk[8] = {
  -1, -2, -3, -4, -5, -6, -7, -8
};
#else
#define CLOBBER_FP
#endif

/* Not a4, which -fbaserel reserves.  */
#define CLOBBER							\
  __asm__ volatile ("movem.l _junk,%%d0-%%d7/%%a0-%%a3"		\
		    ::: "d0", "d1", "d2", "d3", "d4", "d5", "d6",	\
		      "d7", "a0", "a1", "a2", "a3", "memory");		\
  CLOBBER_FP

#define NOIPA __attribute__ ((noipa))
#define SAR NOIPA __saveallregs

struct s4 { short a, b; };
struct s8 { long a, b; };
struct s12 { long a, b, c; };

volatile int g = 1;

NOIPA void plain (void) { CLOBBER; g++; }
SAR void fv (void) { CLOBBER; plain (); }
SAR char fc (void) { CLOBBER; plain (); return g; }
SAR int fi (void) { CLOBBER; plain (); return g; }
SAR volatile int *fp (void) { CLOBBER; plain (); return &g; }
SAR long long fll (void) { CLOBBER; plain (); return ((long long) g << 32) | g; }
SAR float ff (void) { CLOBBER; plain (); return g; }
SAR double fd (void) { CLOBBER; plain (); return g; }
SAR long double fld (void) { CLOBBER; plain (); return g; }
SAR _Complex float fcf (void) { CLOBBER; plain (); return g; }
SAR _Complex double fcd (void) { CLOBBER; plain (); return g; }
SAR struct s4 fs4 (void) { struct s4 r; CLOBBER; plain (); r.a = r.b = g; return r; }
SAR struct s8 fs8 (void) { struct s8 r; CLOBBER; plain (); r.a = r.b = g; return r; }
SAR struct s12 fs12 (void) { struct s12 r; CLOBBER; plain (); r.a = r.b = r.c = g; return r; }
SAR long fargs (long a, long b __asm ("d1"), long *p __asm ("a1"))
{
  CLOBBER;
  plain ();
  return a + b + *p;
}

/* More than the 32 KB a displacement reaches: the prologue and epilogue
   need a register of their own.  */
SAR int
fbig (int n)
{
  volatile char buf[40000];
  CLOBBER;
  buf[n] = 1;
  plain ();
  return buf[n];
}

/* Likewise, with a frame pointer, which alloca needs.  */
SAR int
fbig_alloca (int n)
{
  volatile char buf[40000];
  volatile char *p = __builtin_alloca (n);
  CLOBBER;
  buf[n] = p[1] = 1;
  plain ();
  return buf[n];
}

/* Has ten values live across CALL, more than there are call-saved data or
   address registers alone, and checks them and that CALL returns true.  */
#define TEST(NAME, CALL)						\
NOIPA void								\
NAME (long a, long b, long c, long d, long e,				\
      long *p, long *q, long *r, long *s, long *t)			\
{									\
  a += 1; b += 2; c += 3; d += 4; e += 5;				\
  p += 1; q += 2; r += 3; s += 4; t += 5;				\
  int before = g;							\
  if (!(CALL) || g != before + 1)					\
    abort ();								\
  if (a != 11 || b != 22 || c != 33 || d != 44 || e != 55)		\
    abort ();								\
  if (*p != 101 || *q != 102 || *r != 103 || *s != 104 || *t != 105)	\
    abort ();								\
}

TEST (t_void, (fv (), 1))
TEST (t_char, fc () == (char) g)
TEST (t_int, fi () == g)
TEST (t_int_ignored, (fi (), 1))
TEST (t_ptr, *fp () == g)
TEST (t_ll, fll () == (((long long) g << 32) | g))
TEST (t_ll_ignored, (fll (), 1))
TEST (t_float, ff () == g)
TEST (t_double, fd () == g)
TEST (t_double_ignored, (fd (), 1))
TEST (t_ldouble, fld () == g)
TEST (t_cfloat, fcf () == g)
TEST (t_cdouble, fcd () == g)
TEST (t_s4, fs4 ().b == g)
TEST (t_s8, fs8 ().b == g)
TEST (t_s12, fs12 ().c == g)
TEST (t_s12_ignored, (fs12 (), 1))
TEST (t_args, fargs (1, 2, p) == 104)
TEST (t_big, fbig (39999) == 1)
TEST (t_big_alloca, fbig_alloca (100) == 1)

__saveallregs void (*volatile pv) (void) = fv;
__saveallregs struct s8 (*volatile ps8) (void) = fs8;
TEST (t_indirect, (pv (), 1))
TEST (t_indirect_s8, ps8 ().a == g)

/* A pointer to a saveallregs function can point to an ordinary one, so a call
   through it keeps nothing.  */
typedef __saveallregs void sar_fn (void);
void (*pplain) (void) = plain;
sar_fn **volatile pp = &pplain;
volatile int zero;
TEST (t_pointer_to_pointer, ((*pp) (), 1))
TEST (t_conditional, ((zero ? fv : plain) (), 1))

#ifdef __HAVE_68881__
/* Likewise with eight values live in FP registers.  */
#define TEST_FP(NAME, CALL)						\
NOIPA void								\
NAME (double *x)							\
{									\
  double a = x[0] + 1, b = x[1] + 1, c = x[2] + 1, d = x[3] + 1;	\
  double e = x[4] + 1, f = x[5] + 1, g = x[6] + 1, h = x[7] + 1;	\
  __asm__ ("" : "+f" (a), "+f" (b), "+f" (c), "+f" (d));		\
  __asm__ ("" : "+f" (e), "+f" (f), "+f" (g), "+f" (h));		\
  if (!(CALL))								\
    abort ();								\
  if (a != 1 || b != 2 || c != 3 || d != 4				\
      || e != 5 || f != 6 || g != 7 || h != 8)				\
    abort ();								\
}

TEST_FP (t_fp_void, (fv (), 1))
TEST_FP (t_fp_int, fi () != 0)
TEST_FP (t_fp_double, fd () != 0)
TEST_FP (t_fp_double_ignored, (fd (), 1))
TEST_FP (t_fp_cfloat, fcf () != 0)
TEST_FP (t_fp_s12, fs12 ().c != 0)
TEST_FP (t_fp_big, fbig (39999) == 1)
TEST_FP (t_fp_big_alloca, fbig_alloca (100) == 1)
TEST_FP (t_fp_indirect, (pv (), 1))

/* As compiled without an FPU: it doesn't save fp0 and fp1, which a function
   it calls changes.  */
extern __saveallregs void fv_without_fpu (void);
__asm__ ("	.text\n"
	 "	.even\n"
	 "	.globl	_fv_without_fpu\n"
	 "_fv_without_fpu:\n"
	 "	fmove.l	#-1,fp0\n"
	 "	fmove.l	#-1,fp1\n"
	 "	rts\n");
TEST_FP (t_fp_without_fpu, (fv_without_fpu (), 1))

/* Returns its value in fp0 and in d0/d1, for soft-float callers.  An FPU
   caller, which doesn't know, must not keep anything in these.  */
extern __saveallregs double fd_also_in_d0 (void);
__asm__ ("	.text\n"
	 "	.even\n"
	 "	.globl	_fd_also_in_d0\n"
	 "_fd_also_in_d0:\n"
	 "	fmove.l	#1,fp0\n"
	 "	move.l	#0x3ff00000,d0\n"
	 "	moveq	#0,d1\n"
	 "	rts\n");

NOIPA long
keep (long a __asm ("d0"), long b __asm ("d1"))
{
  fd_also_in_d0 ();
  return a * 10 + b;
}
#endif

/* A nested function is called through a trampoline, which changes the
   static chain register.  */
#ifndef NO_TRAMPOLINES
NOIPA void
call_nested (__saveallregs void (*f) (void))
{
  register long in_d0 __asm ("d0");
  long v[4] = { 1, 2, 3, 4 };
  long *p = v, *q = v + 1;
  __asm__ ("" : "+a" (p), "+a" (q));
  __asm__ ("moveq #7,%0" : "=d" (in_d0));
  long a = in_d0;
  f ();
  if (a != 7 || *p != 1 || *q != 2)
    abort ();
}

/* With an argument in a0, the static chain goes in a1.  */
NOIPA void
call_nested_a0 (__saveallregs void (*f) (long *__asm ("a0")))
{
  long v[4] = { 1, 2, 3, 4 };
  long *p = v, *q = v + 1;
  __asm__ ("" : "+a" (p), "+a" (q));
  f (p);
  if (*p != 1 || *q != 2)
    abort ();
}

NOIPA void
t_nested (void)
{
  volatile int count = 0;
  SAR void nested (void) { CLOBBER; count++; }
  SAR void nested_a0 (long *p __asm ("a0")) { CLOBBER; count += *p; }
  call_nested (nested);
  call_nested_a0 (nested_a0);
  if (count != 2)
    abort ();
}
#endif

int
main (void)
{
  static long v[] = { 0, 101, 102, 103, 104, 105 };
#define RUN(NAME) NAME (10, 20, 30, 40, 50, v, v, v, v, v)
  RUN (t_void);
  RUN (t_char);
  RUN (t_int);
  RUN (t_int_ignored);
  RUN (t_ptr);
  RUN (t_ll);
  RUN (t_ll_ignored);
  RUN (t_float);
  RUN (t_double);
  RUN (t_double_ignored);
  RUN (t_ldouble);
  RUN (t_cfloat);
  RUN (t_cdouble);
  RUN (t_s4);
  RUN (t_s8);
  RUN (t_s12);
  RUN (t_s12_ignored);
  RUN (t_args);
  RUN (t_big);
  RUN (t_big_alloca);
  RUN (t_indirect);
  RUN (t_indirect_s8);
  RUN (t_pointer_to_pointer);
  RUN (t_conditional);
#ifdef __HAVE_68881__
  static double x[] = { 0, 1, 2, 3, 4, 5, 6, 7 };
  t_fp_void (x);
  t_fp_int (x);
  t_fp_double (x);
  t_fp_double_ignored (x);
  t_fp_cfloat (x);
  t_fp_s12 (x);
  t_fp_big (x);
  t_fp_big_alloca (x);
  t_fp_indirect (x);
  t_fp_without_fpu (x);
  if (keep (1, 2) != 12)
    abort ();
#endif
#ifndef NO_TRAMPOLINES
  t_nested ();
#endif
  return 0;
}
