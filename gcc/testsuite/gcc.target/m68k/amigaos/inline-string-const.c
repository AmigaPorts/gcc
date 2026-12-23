/* From -O2, up to 5 characters of a constant string are compared with
   immediates, without a loop or a call.  strcmp compares the terminator
   too.  */

/* { dg-do compile } */
/* { dg-options "-O2" } */

int f3 (const char *s) { return __builtin_strcmp (s, "abc"); }
int f4 (const char *s) { return __builtin_strcmp (s, "abcd"); }
int f5 (const char *s) { return __builtin_strncmp (s, "abcdefgh", 5); }
int f6 (const char *s) { return __builtin_memcmp (s, "abcdefgh", 5); }

/* { dg-final { scan-assembler-not {cmp\.b d[0-7],d[0-7]|dbne} } } */
/* { dg-final { scan-assembler-not {_(str|strn|mem)cmp} } } */
