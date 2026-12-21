/* An explicit regparm attribute applies to built-in functions, also in the
   calls that gcc generates itself: memcpy for a structure copy, and puts for
   printf.  The -mregparm option doesn't apply to them.  */
/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -mregparm=3" } */

typedef __SIZE_TYPE__ size_t;

__attribute__ ((regparm (3))) size_t strlen (const char *);
__attribute__ ((regparm (3))) void *memcpy (void *, const void *, size_t);
__attribute__ ((regparm (3))) void *malloc (size_t);
__attribute__ ((regparm (3))) int puts (const char *);
int printf (const char *, ...);

/* Caller and callee use the same registers, so nothing goes on the stack.  */
size_t f1 (const char *s) { return strlen (s); }
void *f2 (void *d, const void *s, size_t n) { return memcpy (d, s, n); }
void *f3 (size_t n) { return malloc (n); }
void f4 (const char *s) { printf ("%s\n", s); }
struct big { char c[5000]; };
void f5 (struct big *a, const struct big *b) { *a = *b; }
/* { dg-final { scan-assembler-times {\tj(?:ra|sr) _memcpy} 2 } } */
/* { dg-final { scan-assembler-times {\tjra _puts} 1 } } */

/* Two stack arguments, the only ones.  */
size_t strspn (const char *, const char *);
size_t f6 (const char *a, const char *b) { return strspn (a, b); }
/* { dg-final { scan-assembler-times {-\(sp\)} 2 } } */
