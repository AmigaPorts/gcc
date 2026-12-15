/* { dg-do run } */
/* The compare of POSITIVE, which is always 1, with a flag: its value is
   known only once the bit-field is expanded, and the register allocator
   puts the constant in the compare in place of the register, as the first
   operand.  -Os crashed when it redirected the jump (patch_jump_insn).  */

struct number { long val; unsigned msb : 1; };

static int calls;

[[gnu::noipa]] static void
next (long *)
{
  calls++;
}

/* Calls next () once for each flag up to and including the first 0.  */
[[gnu::noipa]] static void
f (const struct number *p, const bool *flags)
{
  int count = 0;
  long result;
  struct number n = *p;

  do
    {
      struct number r;
      r.msb = 0;
      bool positive = (signed char) ((unsigned char *) &r)[4] >= 0;
      bool flag = flags[count++];
      n.msb = positive ^ flag;
      if (positive != flag)
	break;
    }
  while ((signed char) ((unsigned char *) &n)[4] >= 0);

  for (; count; --count)
    next (&result);
}

int
main (void)
{
  static const struct number n = { 0, 1 };
  static const bool flags[] = { true, true, true, false, true };

  f (&n, flags);
  if (calls != 4)
    __builtin_abort ();
  f (&n, flags + 3);
  if (calls != 5)
    __builtin_abort ();
  return 0;
}
