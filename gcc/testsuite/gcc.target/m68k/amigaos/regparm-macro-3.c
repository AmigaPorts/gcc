/* -mregparm=3 defines __REGPARM__ as 3, and not __SASREGPARM__.  */
/* { dg-do preprocess } */
/* { dg-skip-if "the board passes arguments in registers" { *-*-* } { "-mregparm*" "-msasregparm" } { "" } } */
/* { dg-options "-mregparm=3" } */

#if __REGPARM__ != 3
#error __REGPARM__ is not 3
#endif
#ifdef __SASREGPARM__
#error __SASREGPARM__ without -msasregparm
#endif
