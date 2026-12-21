/* A built-in function with a register entry and a stack entry, as a C library
   can define it: calls through its header use the first, and calls without a
   prototype, as in old code, the second.  */
/* { dg-do run } */
/* { dg-additional-options "-mregparm-stack-entry -fno-ipa-icf" } */
/* { dg-skip-if "not supported together" { *-*-* } { "-flto" "-mshort" "-mrtd" } { "" } } */

typedef __SIZE_TYPE__ size_t;

extern void abort (void);

/* The header.  */
__attribute__ ((regparm (3))) size_t strnlen (const char *, size_t);
__attribute__ ((regparm (3))) char *stpncpy (char *, const char *, size_t);

/* The library.  */
__attribute__ ((noipa, optimize ("no-tree-loop-distribute-patterns"))) size_t
strnlen (const char *s, size_t n)
{
  size_t i = 0;
  while (i < n && s[i])
    i++;
  return i;
}

__attribute__ ((noipa, optimize ("no-tree-loop-distribute-patterns"))) char *
stpncpy (char *d, const char *s, size_t n)
{
  size_t i = 0;
  while (i < n && s[i])
    {
      d[i] = s[i];
      i++;
    }
  if (i < n)
    d[i] = 0;
  return d + i;
}

/* Old code: the same functions under their C names, on the stack.  */
extern size_t old_strnlen (const char *, size_t) __asm ("_strnlen");
extern char *old_stpncpy (char *, const char *, size_t) __asm ("_stpncpy");

int
main (void)
{
  static char buf[20];
  const char *volatile s = "register";

  if (strnlen (s, 100) != 8 || strnlen (s, 3) != 3)
    abort ();
  if (old_strnlen (s, 100) != 8 || old_strnlen (s, 3) != 3)
    abort ();
  if (stpncpy (buf, s, 20) != buf + 8 || buf[7] != 'r' || buf[8])
    abort ();
  if (old_stpncpy (buf, s + 2, 20) != buf + 6 || buf[0] != 'g' || buf[6])
    abort ();
  return 0;
}
