/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer -fdump-tree-lim2-details" } */
/* { dg-additional-options "--param=lim-speculative-member-loads=1" { target { ! *-*-amigaos* } } } */

/* A structure can be allocated with the size of an older version, so only an
   access at or behind the end of a member shows that it can be read.  */

struct info
{
  long count;
  long version;
  long added;
  long added_later;
};

long
older (struct info *a, char *p, int n)
{
  long sum = 0;
  do
    {
      sum += a->count;
      if (*p++ && a->version >= 2)
	sum += a->added;
      a->count++;
    }
  while (--n);
  return sum;
}

/* The access to VERSION is enough for itself and for COUNT.  */

long
newer (struct info *b, char *p, int n)
{
  long sum = 0;
  do
    {
      b->version++;
      if (*p++)
	sum += b->count;
      if (*p++)
	sum += b->added;
    }
  while (--n);
  return sum;
}

/* Of several accesses the last one in the structure counts, in any order.  */

long
several (struct info *c, char *p, int n)
{
  long sum = 0;
  do
    {
      c->count++;
      c->added_later++;
      c->version++;
      if (*p++)
	sum += c->added;
    }
  while (--n);
  return sum;
}

/* Each iteration of the outer loop accesses COUNT, but only the inner loop
   accesses ADDED_LATER as well.  ADDED may leave the inner loop only.  */

long
nested (struct info *d, char *p, int n, int m)
{
  long sum = 0;
  do
    {
      d->count++;
      if (*p++)
	{
	  int i = m;
	  do
	    {
	      d->added_later++;
	      if (*p++)
		sum += d->added;
	    }
	  while (--i);
	}
    }
  while (--n);
  return sum;
}

/* The code for a bit-field can read all of the word that it is in, which
   goes on behind FLAG.  */

struct bits
{
  long count;
  unsigned int low : 3;
  unsigned int high : 5;
  char flag;
  short rest;
  short last;
};

long
bit_field (struct bits *e, char *p, int n)
{
  long sum = 0;
  do
    {
      e->flag++;
      if (*p++)
	sum += e->low;
    }
  while (--n);
  return sum;
}

long
bit_field_word (struct bits *f, char *p, int n)
{
  long sum = 0;
  do
    {
      f->last++;
      if (*p++)
	sum += f->low;
    }
  while (--n);
  return sum;
}

/* { dg-final { scan-tree-dump-not "Moving statement \[^\n\]*a_\[0-9\]+\\(D\\)->(version|added)" "lim2" } } */
/* { dg-final { scan-tree-dump "Moving statement \[^\n\]*b_\[0-9\]+\\(D\\)->count" "lim2" } } */
/* { dg-final { scan-tree-dump-not "Moving statement \[^\n\]*b_\[0-9\]+\\(D\\)->added" "lim2" } } */
/* { dg-final { scan-tree-dump "Moving statement \[^\n\]*c_\[0-9\]+\\(D\\)->added;" "lim2" } } */
/* { dg-final { scan-tree-dump "Moving statement \[^\n\]*d_\[0-9\]+\\(D\\)->added;\n\[^\n\]*out of loop 2" "lim2" } } */
/* { dg-final { scan-tree-dump-not "Moving statement \[^\n\]*e_\[0-9\]+\\(D\\)->low" "lim2" } } */
/* { dg-final { scan-tree-dump "Moving statement \[^\n\]*f_\[0-9\]+\\(D\\)->low" "lim2" } } */
