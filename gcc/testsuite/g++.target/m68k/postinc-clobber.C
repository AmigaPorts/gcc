/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer" } */

/* The start of the lifetime of the new slot is a clobber behind the call.
   There is no instruction for it, so the increment must go behind the load.  */

inline void *operator new (__SIZE_TYPE__, void *p) { return p; }

extern void release (int);

struct slot
{
  int value;
  slot () {}
};

void
reset (slot *p, int n)
{
  do
    {
      int old = p->value;
      if (old)
	release (old);
      new (p) slot;
      p++;
    }
  while (--n);
}

/* { dg-final { scan-assembler {move\.?l \(?%?a[0-7]@?\)?\+,%?d[0-7]} } } */
/* { dg-final { scan-assembler-not {addq?\.?l #4,%?a[0-7]} } } */
