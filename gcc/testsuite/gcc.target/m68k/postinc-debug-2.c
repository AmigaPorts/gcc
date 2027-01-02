/* { dg-do compile } */
/* { dg-options "-O2 -g -m68000 -fdump-rtl-final" } */

/* As in postinc-debug.c, but with -O2.  */

int stop (void);
void g (int);

/* BEFORE is not in *P behind the store.  */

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

/* PTR is the incremented variable at the end of the loop.  */

void
direct (int *ptr, int k, int n)
{
  do
    {
      *ptr = k;
      if (stop ())
	return;
      g (k);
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

/* { dg-final { scan-rtl-dump-not {\(var_location before \(mem} "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location ptr \(plus:SI \(reg[^()]*\)\s*\(const_int -4 } "final" } } */
/* { dg-final { scan-rtl-dump-not {\(var_location ptr \(plus:SI \(reg[^()]*\)\s*\(const_int 4 } "final" } } */
/* { dg-final { scan-rtl-dump {\(var_location conv \(reg} "final" } } */
/* { dg-final { scan-rtl-dump-not {\(var_location conv \(plus} "final" } } */
