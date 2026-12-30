/* { dg-do compile } */
/* { dg-options "-Og -g -m68000 -fdump-rtl-final" } */

/* The variables before and behind an increment share a register, and a load
   can move behind other statements.  Check where the debugger looks for the
   values of variables then.  */

int stop (void);
int stop2 (void);
void g (int);

/* OLD has the value of X behind the store, so it is not in *P there.  */

void
sink_load (int *p, int k, int n)
{
  do
    {
      int x = *p;
      k = k * 3 + n;
      *p = x + k;
      int old = x;
      g (k);
      p++;
    }
  while (--n);
}

/* The same if BEFORE is the only variable that has the loaded value.  */

void
single_use (int *p, int n)
{
  do
    {
      int before = (*p)++;
      g (n);
      p++;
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
converted (unsigned p, int k, int n)
{
  do
    {
      int *q = (int *) p;
      *q = k;
      if (stop ())
	return;
      int *conv = q + 1;
      g (k);
      p += 4;
    }
  while (--n);
}

/* The loop is left behind the increment.  */

int
left_behind (int *p, int k, int n)
{
  while (1)
    {
      *p = k;
      if (stop ())
	break;
      p++;
    }
  int *behind = p;
  g (k);
  g (n);
  return k;
}

/* The loop is left in front of the increment.  */

int
left_in_front (int *p, int k, int n)
{
  while (1)
    {
      if (stop ())
	break;
      *p = k;
      g (n);
      p++;
    }
  int *front = p;
  g (k);
  g (n);
  return k;
}

/* Both ways out of the loop are in front of the increment, but not that out
   of the function.  */

int
left_in_front_twice (int *p, int k, int n)
{
  while (1)
    {
      if (stop ())
	break;
      g (n);
      if (stop2 ())
	break;
      *p = k;
      if (stop ())
	return 1;
      p++;
    }
  int *front2 = p;
  g (k);
  return 0;
}

/* The same out of an inner loop and through another block.  */

int
left_in_front_nested (int *p, int k, int n)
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
      *p = k;
      if (stop ())
	return 1;
      p++;
    }
 out:;
  int *front3 = p;
  g (k);
  return 0;
}

/* The loop is left in front of the increment or behind it, so that nothing
   has the value for sure.  */

int
left_both (int *p, int k, int n)
{
  while (1)
    {
      if (stop ())
	break;
      *p = k;
      if (stop2 ())
	break;
      p++;
    }
  int *both = p;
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
