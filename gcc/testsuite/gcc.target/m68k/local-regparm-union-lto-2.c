/* { dg-do run } */
/* { dg-require-effective-target lto } */
/* { dg-skip-if "-mregparm has the same problem" { *-*-* } { "-mregparm*" "-msasregparm" } } */
/* { dg-options "-O2 -w -flto" } */
/* { dg-additional-sources "local-regparm-union-lto-3.c" } */

/* The other file defines GET with an int * as the parameter, and GETB and GETH
   with a union where this one has a structure of bytes.  */

typedef union { long i; int *p; } U __attribute__ ((transparent_union));

struct bytes { char c[4]; };
struct bytes2 { char c[2]; };

extern int get (U);
extern int getb (struct bytes);
extern int geth (int, struct bytes2);
int a[2] = {3, 4};

int __attribute__ ((noinline, noclone))
test (int *p)
{
  return get (p) + get (p + 1);
}

int __attribute__ ((noinline, noclone))
testb (struct bytes *b, struct bytes2 *h)
{
  return getb (b[0]) + getb (b[1]) + geth (1, h[0]) + geth (2, h[1]);
}

struct bytes b[2] = { { { 1, 2, 3, 4 } }, { { 5, 6, 7, 8 } } };
struct bytes2 h[2] = { { { 10, 20 } }, { { 30, 40 } } };

int
main (void)
{
  if (test (a) != 7 || testb (b, h) != 12 + 1 * 20 + 2 * 40)
    __builtin_abort ();
  return 0;
}
