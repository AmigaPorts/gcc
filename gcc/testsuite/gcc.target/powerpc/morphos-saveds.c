/* Shrink wrapping must not move the base restore past a DREL load.  */
/* { dg-do compile { target powerpc-*-morphos* } } */
/* { dg-options "-O2 -mbaserel32 -noixemul -fshrink-wrap" } */

int enabled;
extern void g (void);

void __saveds
hook (void)
{
  if (enabled)
    g ();
}

/* { dg-final { scan-assembler {bl __restore_r13.*enabled@drel@ha} } } */
/* { dg-final { scan-assembler-not {enabled@drel@ha.*bl __restore_r13} } } */
