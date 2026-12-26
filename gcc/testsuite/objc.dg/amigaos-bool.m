/* { dg-do run { target m68k-*-amigaos* } } */

#include <exec/types.h>
#include <objc/objc.h>
#include <objc/Object.h>

typedef char check_size[sizeof (BOOL) == 2 ? 1 : -1];

@interface Check : Object
+ (BOOL) echo: (BOOL) b;
@end

@implementation Check
+ (BOOL) echo: (BOOL) b
{
  return b;
}
@end

int
main (void)
{
  return [Check echo: (BOOL) 0x1234] != 0x1234 || [Check echo: YES] != YES;
}
