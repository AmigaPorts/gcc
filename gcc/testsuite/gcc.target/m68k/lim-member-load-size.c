/* { dg-do compile } */
/* { dg-options "-Os -m68000 -fomit-frame-pointer -fdump-tree-lim2-details" } */
/* { dg-additional-options "--param=lim-speculative-member-loads=1" { target { ! *-*-amigaos* } } } */

/* As in lim-member-load.c every iteration accesses *S, but the load of
   S->step stays in the loop when optimizing for size: outside it needs a
   register more, which has to be saved.  */

struct state
{
  int step;
  int sum;
};

void
add_steps (struct state *s, short *p, int n)
{
  do
    {
      s->sum++;
      if (*p++)
	s->sum += s->step;
    }
  while (--n);
}

/* The option of the function counts, not that of the file.  */

void __attribute__ ((optimize ("O2")))
add_steps_fast (struct state *t, short *p, int n)
{
  do
    {
      t->sum++;
      if (*p++)
	t->sum += t->step;
    }
  while (--n);
}

/* { dg-final { scan-tree-dump-not "Moving statement \[^\n\]*s_\[0-9\]+\\(D\\)->step" "lim2" } } */
/* { dg-final { scan-tree-dump "Moving statement \[^\n\]*t_\[0-9\]+\\(D\\)->step" "lim2" } } */
