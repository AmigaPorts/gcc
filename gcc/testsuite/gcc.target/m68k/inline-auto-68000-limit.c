/* -finline-limit=30 gives the automatic inliner a budget of 15,
   the same value as the generic default.  Respect the explicit limit.  */
/* { dg-do compile } */
/* { dg-options "-O2 -m68000 -fno-early-inlining -finline-limit=30 -fdump-ipa-inline" } */
/* { dg-final { scan-ipa-dump-not " = mix " "inline" } } */

#include "inline-auto-68000.c"
