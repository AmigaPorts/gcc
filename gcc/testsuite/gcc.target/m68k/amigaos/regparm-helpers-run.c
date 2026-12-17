/* { dg-do run } */
/* The integer helpers of libgcc, which take their arguments in registers,
   against a multiply by shifts and adds and a divide by shifts and
   subtracts.  */

typedef unsigned long u32;
typedef unsigned long long u64;
typedef long s32;
typedef long long s64;

/* ixemul's libc.a calls this one, with its arguments on the stack.  */
extern __stdargs u64 __muldi3 (u64, u64);

/* One operation each: no divide and modulo share a call.  */
#define OP(NAME, TYPE, OPERATOR) \
  [[gnu::noipa]] static TYPE NAME (TYPE a, TYPE b) { return a OPERATOR b; }
OP (mul32, u32, *)
OP (udiv32, u32, /)
OP (umod32, u32, %)
OP (div32, s32, /)
OP (mod32, s32, %)
OP (mul64, u64, *)
OP (udiv64, u64, /)
OP (umod64, u64, %)
OP (div64, s64, /)
OP (mod64, s64, %)

/* And both at once, for which there is one 32-bit helper.  */
[[gnu::noipa]] static s32
divmod32 (s32 a, s32 b, s32 *r)
{
  *r = a % b;
  return a / b;
}

static u64
shift_add (u64 a, u64 b)
{
  u64 sum = 0;
  for (; b; b >>= 1, a <<= 1)
    if (b & 1)
      sum += a;
  return sum;
}

/* Bit by bit; returns a / b and stores the remainder in *R.  */
static u64
shift_subtract (u64 a, u64 b, u64 *r)
{
  u64 q = 0, rest = 0;
  for (int i = 0; i < 64; i++, a <<= 1)
    {
      int carry = rest >> 63;
      rest = rest << 1 | a >> 63;
      q <<= 1;
      if (carry || rest >= b)
	{
	  rest -= b;
	  q |= 1;
	}
    }
  *r = rest;
  return q;
}

#define CHECK(COND) do { if (!(COND)) __builtin_abort (); } while (0)

static void
check32 (u32 a, u32 b)
{
  CHECK (mul32 (a, b) == (u32) shift_add (a, b));
  if (!b)
    return;

  u64 r, q = shift_subtract (a, b, &r);
  CHECK (udiv32 (a, b) == q && umod32 (a, b) == r);

  s32 sa = a, sb = b;
  if (sa == -0x7fffffffL - 1 && sb == -1)
    return;
  u32 ua = sa < 0 ? -a : a, ub = sb < 0 ? -b : b;
  q = shift_subtract (ua, ub, &r);
  s32 sq = (sa < 0) != (sb < 0) ? -q : q, sr = sa < 0 ? -r : r, r2;
  CHECK (div32 (sa, sb) == sq && mod32 (sa, sb) == sr);
  CHECK (divmod32 (sa, sb, &r2) == sq && r2 == sr);
}

static void
check64 (u64 a, u64 b)
{
  CHECK (mul64 (a, b) == shift_add (a, b));
  CHECK (__muldi3 (a, b) == mul64 (a, b));
  if (!b)
    return;

  u64 r, q = shift_subtract (a, b, &r);
  CHECK (udiv64 (a, b) == q && umod64 (a, b) == r);

  s64 sa = a, sb = b;
  if (sa == -0x7fffffffffffffffLL - 1 && sb == -1)
    return;
  q = shift_subtract (sa < 0 ? -a : a, sb < 0 ? -b : b, &r);
  s64 sq = (sa < 0) != (sb < 0) ? -q : q, sr = sa < 0 ? -r : r;
  CHECK (div64 (sa, sb) == sq && mod64 (sa, sb) == sr);
}

int
main (void)
{
  static const u32 edge[] = {
    0, 1, 2, 3, 10, 0x7fff, 0x8000, 0xffff, 0x10000, 0x10001, 0xffffff,
    0x1000000, 0x7fffffff, 0x80000000, 0x80000001, 0xffff0000, 0xfffffffe,
    0xffffffff
  };
  enum { n = sizeof edge / sizeof *edge };
  u32 x = 0x12345678;

  for (int i = 0; i < n; i++)
    for (int j = 0; j < n; j++)
      {
	check32 (edge[i], edge[j]);
	check64 ((u64) edge[i] << 32 | edge[j], edge[(i + j) % n]);
	check64 (edge[i], (u64) edge[j] << 32 | edge[(i * 5 + j) % n]);
      }

  /* The high words of the dividend and the divisor are the same, and the
     estimate of the quotient, 0xffff, is one too large or right.  */
  check64 (0x80007ffe00000000, 0x8000ffff);
  check64 (0x80007ffe00050000, 0x8000ffff);

  for (int i = 0; i < 300; i++)
    {
      u32 v[4];
      for (int j = 0; j < 4; j++)
	{
	  x ^= x << 13;
	  x ^= x >> 17;
	  x ^= x << 5;
	  v[j] = x;
	}
      /* Operands of every width.  */
      check32 (v[0] >> (i & 31), v[1] >> (v[2] & 31));
      check64 (((u64) v[0] << 32 | v[1]) >> (i & 63),
	       ((u64) v[2] << 32 | v[3]) >> (v[0] & 63));
    }
  return 0;
}
