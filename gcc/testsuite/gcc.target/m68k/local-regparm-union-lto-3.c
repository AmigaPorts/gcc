/* { dg-do compile } */
/* { dg-options "-O2" } */

/* For local-regparm-union-lto-2.c.  */

int r;

int __attribute__ ((noinline, noclone))
get (int *p)
{
  r++;
  return *p;
}

struct bytes { char c[4]; };
struct bytes2 { char c[2]; };

int __attribute__ ((noinline, noclone))
getb (union { long l; struct bytes b; } u)
{
  r++;
  return u.b.c[3];
}

int __attribute__ ((noinline, noclone))
geth (int n, union { short s; struct bytes2 b; } u)
{
  r++;
  return n * u.b.c[1];
}
