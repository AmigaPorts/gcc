/* inet_aton() and inet_addr() parse dotted addresses in C, without a
   TCP/IP stack: libc-test's IPv4 cases, and whitespace after the address,
   which glibc and the BSDs accept.  As with glibc, a number that overflows
   32 bits is no address, and errno is left as it was.  */
/* { dg-do run } */
/* { dg-xfail-run-if "ixemul's libraries have the old BSD parser" { *-*-* } { "-mcrt=ixemul" } } */
/* { dg-additional-options "-lsocket" { target libnix } } */
/* { dg-additional-options "-lnet" { target clib2 } } */

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>

static int fails;

static void
check (const char *s, int want_ok, unsigned long want)
{
  struct in_addr a;
  int ok;
  unsigned long addr;

  a.s_addr = 0x12345678;
  errno = EINTR;
  ok = inet_aton (s, &a);
  if (errno != EINTR)
    {
      printf ("inet_aton (\"%s\") changed errno to %d\n", s, errno);
      fails++;
    }
  if (ok != want_ok || (ok && a.s_addr != want))
    {
      printf ("inet_aton (\"%s\") = %d, %08lx; want %d, %08lx\n", s, ok,
	      (unsigned long) a.s_addr, want_ok, want);
      fails++;
    }
  if (!ok && a.s_addr != 0x12345678)
    {
      printf ("inet_aton (\"%s\") wrote %08lx\n", s,
	      (unsigned long) a.s_addr);
      fails++;
    }

  addr = inet_addr (s);
  if (addr != (want_ok ? want : 0xffffffffUL))
    {
      printf ("inet_addr (\"%s\") = %08lx\n", s, addr);
      fails++;
    }
}

int
main (void)
{
  check ("0.0.0.0", 1, 0x00000000);
  check ("127.0.0.1", 1, 0x7f000001);
  check ("10.0.128.31", 1, 0x0a00801f);
  check ("255.255.255.255", 1, 0xffffffff);
  check ("1.2.03.4", 1, 0x01020304);
  check ("1.2.0x33.4", 1, 0x01023304);
  check ("1.2.0XAB.4", 1, 0x0102ab04);
  check ("1.2.0xabcd", 1, 0x0102abcd);
  check ("1.0xabcdef", 1, 0x01abcdef);
  check ("00377.0x0ff.65534", 1, 0xfffffffe);
  check ("10.0.0.1 trailing", 1, 0x0a000001);

  check ("", 0, 0);
  check (".1.2.3", 0, 0);
  check ("1..2.3", 0, 0);
  check ("1.2.3.", 0, 0);
  check ("1.2.3.4.5", 0, 0);
  check ("1.2.3.a", 0, 0);
  check ("1.256.2.3", 0, 0);
  check ("1.2.4294967296.3", 0, 0);
  check ("1.2.-4294967295.3", 0, 0);
  check ("1.2. 3.4", 0, 0);
  check ("10.0.0.1\xa0", 0, 0);
  check ("4294967295", 1, 0xffffffff);
  check ("4294967296", 0, 0);
  check ("99999999999", 0, 0);
  check ("0x100000000", 0, 0);

  return fails != 0;
}
