/* { dg-do compile } */
/* { dg-options "-O2 -m68040 -fomit-frame-pointer" } */

/* There are more variables than registers.  The slot of a short one must not
   misalign the longs behind it, which would take longer from the 68020 on:
   no long is at an offset of 2 modulo 4.  */

extern int g (void);
int v[16];

int
f (int *p, short w, short h)
{
  int a = v[0], b = v[1], c = v[2], d = v[3], e = v[4], i = v[5];
  int j = v[6], k = v[7], l = v[8], m = v[9], n = v[10], o = v[11];
  int s = 0;
  for (short y = 0; y < h; y++)
    for (short x = 0; x < w; x++)
      {
	s += g ();
	a += b ^ s; b += c ^ a; c += d ^ b; d += e ^ c; e += i ^ d;
	i += j ^ e; j += k ^ i; k += l ^ j; l += m ^ k; m += n ^ l;
	n += o ^ m; o += a ^ n;
	p[x] = o;
      }
  return s + a + b + c + d + e + i + j + k + l + m + n + o;
}

/* { dg-final { scan-assembler {\.l [^\n]*[0-9]\(%?sp\)} } } */
/* { dg-final { scan-assembler-not {\.l ([^\n]*[^0-9])?([0-9]*[02468])?[26]\(%?sp\)} } } */
/* { dg-final { scan-assembler-not {\.l ([^\n]*[^0-9])?[0-9]*[13579][048]\(%?sp\)} } } */
