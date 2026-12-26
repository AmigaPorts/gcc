/* { dg-do compile { target powerpc-*-warpos* } } */
/* { dg-options "-O2 -Werror=attributes" } */

/* WarpOS SDK callbacks use __saveds and may access SysBase directly.
   The relocatable ABI needs no call to the MorphOS r13 helper.  */
void * __saveds
get_sys_base (void)
{
  return *(void **) 4;
}

/* { dg-final { scan-assembler "lwz" } } */
/* { dg-final { scan-assembler-not "__restore_r13" } } */
