/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer -fdump-tree-lim2-details" } */
/* { dg-additional-options "--param=lim-speculative-member-loads=1" { target { ! *-*-amigaos* } } } */

/* Every iteration accesses S->pos, so the loads of the members in front of it
   can't trap and leave the loop, although they are conditional.  */

struct state
{
  unsigned mask;
  unsigned short *head;
  unsigned char *window;
  int pos;
  int max;
};

void
insert (struct state *s, int n)
{
  do
    {
      s->pos++;
      if (s->pos <= n)
	s->head[s->window[s->pos] & s->mask] = 1;
    }
  while (s->pos != s->max);
}

/* Nothing says that *T can be read if N is zero in every iteration.  */

int
conditional (struct state *t, int *p, int n)
{
  int sum = 0;
  do
    if (*p++)
      sum += t->max;
  while (--n);
  return sum;
}

/* { dg-final { scan-tree-dump "Moving statement \[^\n\]*s_\[0-9\]+\\(D\\)->window" "lim2" } } */
/* { dg-final { scan-tree-dump "Moving statement \[^\n\]*s_\[0-9\]+\\(D\\)->mask" "lim2" } } */
/* { dg-final { scan-tree-dump-not "Moving statement \[^\n\]*t_\[0-9\]+\\(D\\)->max" "lim2" } } */
