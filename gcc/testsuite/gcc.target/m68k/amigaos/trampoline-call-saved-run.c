/* Amiga register-parameter ABI: a call through a pointer to a nested
   function runs a trampoline, which loads the static chain into a register
   that no argument takes.  The call preserves the caller's call-saved
   registers.  */

/* { dg-do run } */
/* { dg-skip-if "amiga register-parameter ABI" { ! { m68k-*-amigaos* } } } */

extern void abort (void);

#define NOIPA __attribute__ ((noipa))
#define CHECK __attribute__ ((used, externally_visible))

typedef long two (long *p __asm ("a0"), long *q __asm ("a1"));
typedef long three (long *p __asm ("a0"), long *q __asm ("a1"),
		    long a __asm ("d0"));

/* With the pointer in a3, these write no call-saved register but the one
   that a trampoline loads.  The asm prevents a sibling call.  */
CHECK NOIPA long
call_two (long *p __asm ("a0"), long *q __asm ("a1"), two *f __asm ("a3"))
{
  long r = f (p, q);
  __asm__ volatile ("" : "+d" (r));
  return r;
}

CHECK NOIPA long
call_three (long *p __asm ("a0"), long *q __asm ("a1"), long a __asm ("d0"),
	    three *f __asm ("a3"))
{
  long r = f (p, q, a);
  __asm__ volatile ("" : "+d" (r));
  return r;
}

/* Calls fnptr with its arguments in args[] and known values in d2-d7 and
   the other address registers, and stores those afterwards.  */
CHECK long args[5];		/* d0, d1, a0, a1, a3 */
CHECK void *fnptr;
CHECK long before[8] = {
  0x12000021, 0x13000031, 0x14000041, 0x15000051, 0x16000061, 0x17000071,
  0x22000122, 0x26000162
};				/* d2-d7, a2, a6 */
CHECK long after[8];
extern long call_kept (void);
__asm__ ("	.text\n"
	 "	.even\n"
	 "	.globl	_call_kept\n"
	 "_call_kept:\n"
	 "	movem.l	d2-d7/a2-a6,-(sp)\n"
	 "	pea	1f\n"
	 "	move.l	_fnptr,-(sp)\n"
	 "	movem.l	_before,d2-d7/a2/a6\n"
	 "	movem.l	_args,d0/d1/a0/a1/a3\n"
	 "	rts\n"
	 "1:	movem.l	d2-d7/a2/a6,_after\n"
	 "	movem.l	(sp)+,d2-d7/a2-a6\n"
	 "	rts\n");

static void
check (void *caller, long result)
{
  int i;

  fnptr = caller;
  if (call_kept () != result)
    abort ();
  for (i = 0; i < 8; i++)
    if (after[i] != before[i])
      abort ();
}

int
main (void)
{
  volatile long k = 1000;
  long v[2] = { 1, 20 };

  long nested_two (long *p __asm ("a0"), long *q __asm ("a1"))
  {
    return *p + *q + k;
  }
  long nested_three (long *p __asm ("a0"), long *q __asm ("a1"),
		     long a __asm ("d0"))
  {
    return *p + *q + a + k;
  }
  /* Without a trampoline, the static chain goes in a2.  */
  NOIPA long nested_four (long *p __asm ("a0"), long *q __asm ("a1"),
			  long a __asm ("d0"), long b __asm ("d1"))
  {
    return *p + *q + a + b + k;
  }

  args[0] = 300;
  args[1] = 5000;
  args[2] = (long) &v[0];
  args[3] = (long) &v[1];
  args[4] = (long) nested_two;
  check (call_two, 1021);
  args[4] = (long) nested_three;
  check (call_three, 1321);
  if (nested_four (&v[0], &v[1], 300, 5000) != 6321)
    abort ();
  return 0;
}
