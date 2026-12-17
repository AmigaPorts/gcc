/* Code hoisting of the same multiply with its operands in both orders, which
   have different costs on the 68040 (AmigaPorts/m68k-amigaos-gcc#518).  */
/* { dg-do compile } */
/* { dg-options "-Os -m68040" } */

struct state { int pad[11]; int frame_samples; };

int
scale (int *coeff, struct state *s, int *out, int which)
{
  if (which)
    return *coeff * s->frame_samples;
  out[0] = 0;
  return s->frame_samples * *coeff;
}
