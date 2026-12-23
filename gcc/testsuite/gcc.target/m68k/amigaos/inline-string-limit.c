/* One character more than inline-string-const.c: strcmp and strncmp are
   loops, and memcmp is a call.  strncmp's loop counts up to 65536
   characters, and with more it is a call.  */

/* { dg-do compile } */
/* { dg-options "-O2" } */

int f1 (const char *s) { return __builtin_strcmp (s, "abcde"); }
int f2 (const char *s) { return __builtin_strncmp (s, "abcdefgh", 6); }
int f3 (const char *s) { return __builtin_memcmp (s, "abcdefgh", 6); }
int f4 (const char *a, const char *b) { return __builtin_strncmp (a, b, 65536); }
int f5 (const char *a, const char *b) { return __builtin_strncmp (a, b, 65537); }

/* { dg-final { scan-assembler-times {cmp\.b d[0-7],d[0-7]} 3 } } */
/* { dg-final { scan-assembler-times {dbne} 2 } } */
/* { dg-final { scan-assembler-not {_strcmp} } } */
/* { dg-final { scan-assembler-times {_strncmp} 1 } } */
/* { dg-final { scan-assembler-times {_memcmp} 1 } } */
