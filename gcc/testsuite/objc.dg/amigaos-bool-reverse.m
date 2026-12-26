/* { dg-do compile { target m68k-*-amigaos* } } */

#include <objc/objc.h>
#include <exec/types.h>

typedef char check_size[sizeof (BOOL) == 2 ? 1 : -1];
