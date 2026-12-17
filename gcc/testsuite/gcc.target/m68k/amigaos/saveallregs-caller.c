/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer" } */
/* The caller of a saveallregs function keeps values in d0, d1, a0 and a1
   across the call, unless they hold the return value: these functions save
   no register.  */

extern __saveallregs void sv (void);
extern __saveallregs int si (void);
extern __saveallregs long long sll (void);

long
loop_void (register long n __asm ("d0"), register long *p __asm ("a0"))
{
  long sum = 0;
  do
    {
      sv ();
      sum += *p++;
    }
  while (--n);
  return sum;
}

void
loop_int (register long n __asm ("d1"), register long *p __asm ("a0"))
{
  do
    *p++ = si ();
  while (--n);
}

void
copy_long_long (register long long *p __asm ("a0"),
		register long long *q __asm ("a1"))
{
  *p = sll ();
  *q = sll ();
}

/* { dg-final { scan-assembler-not {-\(sp\)} } } */
/* { dg-final { scan-assembler-not {movem} } } */
