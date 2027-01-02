/* { dg-do run } */
/* { dg-options "-O2 -fno-tree-ter" } */

/* The or loads one operand with (q)+ and the other one from 4(r), where R is a
   copy of Q from before the increment.  late_combine must not replace R by Q
   there.  */

int words[10];

__attribute__ ((noipa)) void
f (int *p)
{
  int *q = words + 1;
  for (int n = 8; n; n--, q++)
    {
      int t = *q;
      *q = q[-1] | t;
      *p = 3;
    }
}

int
main (void)
{
  int three;
  for (int i = 0; i < 10; i++)
    words[i] = 1 << i;
  f (&three);
  for (int i = 0; i < 9; i++)
    if (words[i] != (2 << i) - 1)
      __builtin_abort ();
  if (words[9] != 1 << 9 || three != 3)
    __builtin_abort ();
  return 0;
}
