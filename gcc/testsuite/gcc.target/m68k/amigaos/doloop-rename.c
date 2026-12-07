/* { dg-do compile } */
/* { dg-options "-Os -m68040" } */

/* regrename keeps the loop counter in a data register: an address register
   needs a cmp.l #-1 in each iteration.  */

struct row
{
  unsigned long width, rowbytes;
  unsigned char depth;
};

extern const unsigned char table1[256], table2[256];

void
packswap (struct row *r, unsigned char *p)
{
  const unsigned char *table;
  unsigned char *end = p + r->rowbytes;

  if (r->depth == 1)
    table = table1;
  else if (r->depth == 2)
    table = table2;
  else
    return;
  for (; p < end; p++)
    *p = table[*p];
}

/* { dg-final { scan-assembler {subq\.l #1,d[0-7]\n\tjcc } } } */
/* { dg-final { scan-assembler-not {#-1,a[0-7]} } } */
