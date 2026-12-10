/* __REGPARM__ is the number of arguments of each kind passed in registers,
   and __SASREGPARM__ marks -msasregparm.  Without these options, neither is
   defined.  */
/* { dg-do preprocess } */
/* { dg-skip-if "the board passes arguments in registers" { *-*-* } { "-mregparm*" "-msasregparm" } { "" } } */

#ifdef __REGPARM__
#error __REGPARM__ without -mregparm
#endif
#ifdef __SASREGPARM__
#error __SASREGPARM__ without -msasregparm
#endif
