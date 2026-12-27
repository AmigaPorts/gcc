/* { dg-do compile { target powerpc-*-warpos* } } */
/* { dg-options "-mclib=newlib" } */

/* Explicitly selecting the SDK's default C library must still work.  */
#if !defined (NEWLIB) || !defined (__newlib__) || defined (__libnix__) \
    || defined (__ixemul__)
#error Wrong WarpOS C library macros
#endif

int value;
