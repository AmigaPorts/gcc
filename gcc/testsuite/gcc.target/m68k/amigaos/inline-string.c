/* strlen, strcmp and strncmp with a constant length are loops, not calls.  */

/* { dg-do compile } */
/* { dg-options "-Os" } */

typedef __SIZE_TYPE__ size_t;

size_t
length (const char *s)
{
  return __builtin_strlen (s);
}

int
compare (const char *a, const char *b)
{
  return __builtin_strcmp (a, b);
}

int
compare_n (const char *a, const char *b)
{
  return __builtin_strncmp (a, b, 5);
}

/* { dg-final { scan-assembler-not {j(sr|ra|mp)|b(sr|ra)} } } */
/* { dg-final { scan-assembler-times {tst\.b \(a[0-7]\)\+} 1 } } */
/* { dg-final { scan-assembler-times {dbne} 1 } } */
