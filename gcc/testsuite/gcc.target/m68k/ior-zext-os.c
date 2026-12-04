/* The low word or byte of a register replaced by a value from memory or
   from another register is or.w or or.b, which iorsi_zext emits with no
   extension: no moveq #0 or and.l #65535 and then an or.l.  */
/* { dg-do compile } */
/* { dg-options "-Os -m68000" } */

unsigned long
setw_mem (unsigned long c, const unsigned short *p)
{
  return (c & 0xffff0000UL) | *p;
}

unsigned long
setw_reg (unsigned long c, unsigned short v)
{
  return (c & 0xffff0000UL) | v;
}

unsigned long
setb_mem (unsigned long c, const unsigned char *p)
{
  return (c & 0xffffff00UL) | *p;
}

/* { dg-final { scan-assembler-times "or\\.w" 2 } } */
/* { dg-final { scan-assembler-times "or\\.b" 1 } } */
/* { dg-final { scan-assembler-not "or\\.l" } } */
