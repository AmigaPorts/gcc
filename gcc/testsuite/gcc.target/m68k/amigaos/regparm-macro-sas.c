/* -msasregparm defines __SASREGPARM__, and __REGPARM__ as 2.  */
/* { dg-do preprocess } */
/* { dg-skip-if "the board passes arguments in registers" { *-*-* } { "-mregparm*" "-msasregparm" } { "" } } */
/* { dg-options "-msasregparm" } */

#if __REGPARM__ != 2
#error __REGPARM__ is not 2
#endif
#ifndef __SASREGPARM__
#error no __SASREGPARM__ with -msasregparm
#endif
