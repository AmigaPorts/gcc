/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer -fdump-tree-lim2-details" } */
/* { dg-additional-options "--param=lim-speculative-member-loads=1" { target { ! *-*-amigaos* } } } */

/* A node can be allocated with the size of the member that KIND says, so an
   access to it doesn't show that the others can be read.  */

union node
{
  struct { int kind; } base;
  struct { int kind; char pad[4000]; int value; } big;
};

int
sum (union node *u, char *p, int n)
{
  int s = 0;
  do
    {
      s += u->base.kind;
      if (*p++)
	s += u->big.value;
    }
  while (--n);
  return s;
}

/* The same for a union in a structure.  */

struct tagged
{
  int kind;
  union { int small; struct { char pad[4000]; int value; } big; } u;
};

int
sum_tagged (struct tagged *t, char *p, int n)
{
  int s = 0;
  do
    {
      s += t->kind;
      if (*p++)
	s += t->u.big.value;
    }
  while (--n);
  return s;
}

/* Here the access in every iteration is behind VALUE, but unions are left alone
   in any case.  */

union pair
{
  struct { int value; int last; } x;
  struct { int value; int last; } y;
};

int
sum_behind (union pair *v, char *p, int n)
{
  int s = 0;
  do
    {
      v->x.last++;
      if (*p++)
	s += v->y.value;
    }
  while (--n);
  return s;
}

/* { dg-final { scan-tree-dump-not "Moving statement \[^\n\]*value" "lim2" } } */
