/* { dg-do compile } */
/* { dg-options "-Og -g -m68000 -fdump-rtl-final" } */

/* The variables before and behind an increment share a register, and a load
   can move behind other statements.  Check where the debugger looks for the
   values of variables then.  Each loop has a pointer with a name of its own:
   in the call behind the store it is one element before the register, or
   nowhere, but not in the register.  */

int stop (void);
int stop2 (void);
void g (int);

/* OLD has the value of X behind the store, so it is not in *P there.  */

void
sink_load (int *ptr_load, int k, int n)
{
  do
    {
      int x = *ptr_load;
      k = k * 3 + n;
      *ptr_load = x + k;
      int old = x;
      g (k);
      ptr_load++;
    }
  while (--n);
}

/* The same if BEFORE is the only variable that has the loaded value.  */

void
single_use (int *ptr_single, int n)
{
  do
    {
      int before = (*ptr_single)++;
      g (n);
      ptr_single++;
    }
  while (--n);
}

/* The increment of PTR moves behind the store.  HERE is PTR from before it,
   and AFTER and PTR at the end of the loop are the incremented one.  */

void
direct (int *ptr, int k, int n)
{
  do
    {
      *ptr = k;
      if (stop ())
	return;
      int *here = ptr;
      g (k);
      int *after = ptr + 1;
      g (n);
      ptr++;
    }
  while (--n);
}

/* The same with a conversion, which the pass removes.  */

void
converted (unsigned ptr_conv, int k, int n)
{
  do
    {
      int *q = (int *) ptr_conv;
      *q = k;
      if (stop ())
	return;
      int *conv = q + 1;
      g (k);
      ptr_conv += 4;
    }
  while (--n);
}

/* The loop is left behind the increment.  */

int
left_behind (int *ptr_behind, int k, int n)
{
  while (1)
    {
      *ptr_behind = k;
      if (stop ())
	break;
      ptr_behind++;
    }
  int *behind = ptr_behind;
  g (k);
  g (n);
  return k;
}

/* The loop is left in front of the increment, the function behind it too.  */

int
left_in_front (int *ptr_front, int k, int n)
{
  while (1)
    {
      if (stop ())
	break;
      *ptr_front = k;
      if (stop2 ())
	return 1;
      ptr_front++;
    }
  int *front = ptr_front;
  g (k);
  g (n);
  return k;
}

/* Both ways out of the loop are in front of the increment, but not that out
   of the function.  */

int
left_in_front_twice (int *ptr_front2, int k, int n)
{
  while (1)
    {
      if (stop ())
	break;
      g (n);
      if (stop2 ())
	break;
      *ptr_front2 = k;
      if (stop ())
	return 1;
      ptr_front2++;
    }
  int *front2 = ptr_front2;
  g (k);
  return 0;
}

/* The same out of an inner loop and through another block.  */

int
left_in_front_nested (int *ptr_front3, int k, int n)
{
  while (1)
    {
      for (int i = 0; i < k; i++)
	if (stop ())
	  {
	    g (i);
	    goto out;
	  }
      if (stop2 ())
	break;
      *ptr_front3 = k;
      if (stop ())
	return 1;
      ptr_front3++;
    }
 out:;
  int *front3 = ptr_front3;
  g (k);
  return 0;
}

/* The loop is left in front of the increment or behind it, so that nothing
   has the value behind the loop for sure.  */

int
left_both (int *ptr_both, int k, int n)
{
  while (1)
    {
      if (stop ())
	break;
      *ptr_both = k;
      if (stop2 ())
	break;
      ptr_both++;
    }
  int *both = ptr_both;
  g (k);
  g (n);
  return k;
}

/* { dg-final { scan-rtl-dump-not {\(var_location old \(mem} "final" } } */
/* { dg-final { scan-rtl-dump-not {\(var_location before \(mem} "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location here \(plus:SI \(reg[^()]*\)\s*\(const_int -4 } "final" } } */
/* { dg-final { scan-rtl-dump-not {\(var_location here \(reg} "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location after \(reg} "final" } } */
/* { dg-final { scan-rtl-dump-not {\(var_location after \(plus} "final" } } */
/* { dg-final { scan-rtl-dump-not {\(var_location ptr \(plus:SI \(reg[^()]*\)\s*\(const_int 4 } "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location conv \(reg} "final" } } */
/* { dg-final { scan-rtl-dump-not {\(var_location conv \(plus} "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location behind \(plus:SI \(reg[^()]*\)\s*\(const_int -4 } "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location front \(reg} "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location front2 \(reg} "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location front3 \(reg} "final" } } */
/* { dg-final { scan-rtl-dump-not {\(var_location both \((reg|plus|mem)} "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location ptr_load \(plus:SI \(reg[^()]*\)\s*\(const_int -4 ((?!var_location ptr_load ).)*\(call_insn } "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location ptr_single \(plus:SI \(reg[^()]*\)\s*\(const_int -4 ((?!var_location ptr_single ).)*\(call_insn } "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location ptr \(plus:SI \(reg[^()]*\)\s*\(const_int -4 ((?!var_location ptr ).)*\(call_insn } "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location ptr_conv \(plus:SI \(reg[^()]*\)\s*\(const_int -4 ((?!var_location ptr_conv ).)*\(call_insn } "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location ptr_behind \(plus:SI \(reg[^()]*\)\s*\(const_int -4 ((?!var_location ptr_behind ).)*\(call_insn } "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location ptr_front \(plus:SI \(reg[^()]*\)\s*\(const_int -4 ((?!var_location ptr_front ).)*\(call_insn } "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location ptr_front2 \(plus:SI \(reg[^()]*\)\s*\(const_int -4 ((?!var_location ptr_front2 ).)*\(call_insn } "final" } } */
/* { dg-final { scan-rtl-dump-not {\(post_inc:SI \(reg((?!call_insn ).)*\(var_location ptr_front3 \(reg} "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location ptr_both \(plus:SI \(reg[^()]*\)\s*\(const_int -4 ((?!var_location ptr_both ).)*\(call_insn } "final" } } */
