/* With -Oz strcmp and strncmp are calls, which are smaller.  strlen is no
   larger inline.  A length that isn't constant is always a call.  */

/* { dg-do compile } */
/* { dg-options "-Oz" } */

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

__attribute__ ((optimize ("O2"))) int
compare_var (const char *a, const char *b, size_t n)
{
  return __builtin_strncmp (a, b, n);
}

/* { dg-final { scan-assembler-not {_strlen} } } */
/* { dg-final { scan-assembler-times {j(sr|ra) _strcmp} 1 } } */
/* { dg-final { scan-assembler-times {j(sr|ra) _strncmp} 2 } } */
