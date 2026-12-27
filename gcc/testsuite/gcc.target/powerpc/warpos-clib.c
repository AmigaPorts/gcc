/* { dg-do compile { target powerpc-*-warpos* } } */
/* { dg-options "-mclib=libnix" } */
/* { dg-error "WarpOS only supports Newlib" "" { target *-*-* } 0 } */

/* The SDK startup, include paths and libraries all require Newlib.  */
int value;
