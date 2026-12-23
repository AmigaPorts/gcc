/* strcmp and strncmp of two pointers that are the same register before
   register allocation: each needs a register of its own in the loop, and the
   pointer keeps its value.  gcc usually folds these calls to 0; with these
   options it doesn't at -O0 and -O1.  */

/* { dg-do run } */
/* { dg-additional-options "-fno-tree-ccp -fno-tree-fre -fno-tree-forwprop" } */
/* { dg-additional-options "-fno-tree-dominator-opts -fno-tree-copy-prop" } */

extern void abort (void);

__attribute__ ((noipa)) int
same (const char *p)
{
  const char *q = p;
  int r = __builtin_strcmp (p, q);
  return r + (p[0] != 'a') + (q[1] != 'b');
}

__attribute__ ((noipa)) int
same_n (const char *p)
{
  const char *q = p;
  int r = __builtin_strncmp (p, q, 9);
  return r + (p[0] != 'a') + (q[1] != 'b');
}

int
main (void)
{
  if (same ("abcdefgh") != 0 || same_n ("abcdefgh") != 0)
    abort ();
  return 0;
}
