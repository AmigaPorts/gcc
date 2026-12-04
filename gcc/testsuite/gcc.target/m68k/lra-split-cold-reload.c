/* The copy in the cold block needs an address register while the loop
   keeps all of them busy.  LRA must not spill a pointer that the loop
   uses for that reload: it splits its live range around the reload.  */
/* { dg-do compile } */
/* { dg-options "-O2 -fomit-frame-pointer -m68000 -fdump-rtl-reload" } */
/* { dg-final { scan-rtl-dump "instead of spilling" "reload" } } */

typedef struct
{
  unsigned char op, bits;
  unsigned short val;
} code;

struct state
{
  unsigned wsize, wnext, bits;
  unsigned char *window;
  unsigned long hold;
  const code *lencode, *distcode;
  unsigned lenbits, distbits;
};

struct stream
{
  unsigned char *next_in, *next_out;
  unsigned avail_in, avail_out;
  struct state *state;
};

void
f (struct stream *strm, unsigned start)
{
  struct state *state = strm->state;
  unsigned char *in = strm->next_in;
  unsigned char *last = in + (strm->avail_in - 5);
  unsigned char *out = strm->next_out;
  unsigned char *end = out + (strm->avail_out - 257);
  unsigned char *from = state->window;
  unsigned wsize = state->wsize, wnext = state->wnext;
  unsigned long hold = state->hold;
  unsigned bits = state->bits;
  const code *lcode = state->lencode, *dcode = state->distcode;
  unsigned lmask = (1U << state->lenbits) - 1;
  unsigned dmask = (1U << state->distbits) - 1;
  const code *here;
  unsigned op, len = start, dist;

  do
    {
      if (bits < 15)
	{
	  hold += (unsigned long) *in++ << bits;
	  bits += 8;
	  hold += (unsigned long) *in++ << bits;
	  bits += 8;
	}
      here = lcode + (hold & lmask);
    dolen:
      op = here->bits;
      hold >>= op;
      bits -= op;
      if (op == 0)
	;
      else if (op & 16)
	{
	  op &= 15;
	  if (op)
	    {
	      if (bits < op)
		;
	      bits += 8;
	    }
	  here = dcode + (hold & dmask);
	  op = here->bits;
	  if (op & 16)
	    {
	      dist = here->val;
	      if (bits < op)
		{
		  if (wnext == 0)
		    {
		      if (op < len)
			{
			  do
			    *out++ = *from++;
			  while (--op);
			  from = out - dist;
			}
		    }
		  else if (wnext < op)
		    {
		      from += wsize + wnext - op;
		      *out++ = *from++;
		      *out++ = *from++;
		      *out++ = *from++;
		      len -= 3;
		    }
		  if (len)
		    {
		      *out++ = *from++;
		      *out++ = *from++;
		    }
		}
	    }
	}
      else if ((op & 64) == 0)
	{
	  here = lcode + here->val + (hold & ((1U << op) - 1));
	  goto dolen;
	}
    }
  while (in < last && out < end);
  len = bits >> 3;
  in -= len;
  strm->avail_in = in < last ? 5 + (last - in) : 5 - (in - last);
  strm->avail_out = out < end ? 257 + (end - out) : 257 - (out - end);
  state->hold = hold;
}
