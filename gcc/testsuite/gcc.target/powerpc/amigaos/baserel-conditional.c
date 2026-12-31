/* A conditional register save must not delay the prologue call past
   the first use of r2.  See AmigaLabs/adtools #14.  */
/* { dg-do compile } */
/* { dg-options "-O2 -mbaserel -fshrink-wrap-separate" } */

extern void mismatch (void);
extern void work (void);

__attribute__ ((baserel_restore))
void
check_base (void **iface)
{
  void *base;
  __asm__ volatile ("mr %0,2 # read_base" : "=r" (base));
  if (base != *iface)
    {
      mismatch ();
      return;
    }
  __asm__ volatile ("" : : : "r29");
  work ();
}

/* { dg-final { scan-assembler "bl __baserel_get_addr.*read_base" } } */

void
call_check (void **iface)
{
  check_base (iface);
}

/* { dg-final { scan-assembler "bl work" } } */
/* { dg-final { scan-assembler-times "read_base" 1 } } */
/* { dg-final { scan-assembler-times "bl __baserel_get_addr" 1 } } */
