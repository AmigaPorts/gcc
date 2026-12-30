/* { dg-do compile } */
/* { dg-options "-O2 -mcpu=5206e -fomit-frame-pointer" } */

/* As spill-slot-align.c, for a CPU where the preferred alignment of the stack
   is 32 bits.  The slot of a long is still only aligned to 16 bits.  */

extern int g (void);
int v[16];
short sv[4];

int
f (int *p, int w, int h)
{
  short w2 = sv[0];
  int a = v[0], b = v[1], c = v[2], d = v[3], e = v[4], i = v[5];
  int j = v[6], k = v[7], l = v[8], m = v[9], n = v[10], o = v[11];
  int s = 0;
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++)
      {
	s += g ();
	sv[1] = w2;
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
