/* At -O2 on the 68000, do not duplicate mix in both callers during
   IPA inlining.  Disable early inlining to isolate the later pass.  */
/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fno-early-inlining -fdump-ipa-inline" } */
/* { dg-final { scan-ipa-dump-times " = mix " 2 "inline" } } */

unsigned
mix (unsigned x)
{
  x ^= x >> 5;
  x += x << 3;
  x ^= x >> 2;
  x += x << 4;
  x ^= x >> 6;
  x += x << 5;
  x ^= x >> 3;
  x += x << 5;
  x ^= x >> 3;
  x += x << 5;
  x ^= x >> 3;
  x += x << 5;
  return x ^ (x >> 7);
}

unsigned
first (unsigned x)
{
  return mix (x) + 1;
}

unsigned
second (unsigned x)
{
  return mix (x) + 2;
}
