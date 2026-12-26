/* { dg-do compile { target powerpc-*-warpos* } } */
/* { dg-options "-O2" } */

/* Hunk executables require a GOT for absolute data addresses.  */
#if !defined (__WARPOS__) || !defined (WARPUP) || !defined (NEWLIB)
#error Missing WarpOS target macros
#endif
#if !defined (__newlib__) || defined (__libnix__) || defined (__ixemul__)
#error Wrong WarpOS C library macros
#endif
#if defined (__MORPHOS__) || defined (__amigaos4__)
#error Wrong PowerPC ABI
#endif

extern int value;

int *
get_value (void)
{
  return &value;
}

/* { dg-final { scan-assembler "\\.got2" } } */
/* { dg-final { scan-assembler-not "value@ha" } } */
