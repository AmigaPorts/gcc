/* { dg-do link { target powerpc-*-warpos* } } */

/* { dg-options "-O2 -fobjc-exceptions" } */

/* The Objective-C runtime and the SDK must agree on the Exec BOOL type.  */
#include <exec/types.h>
#include <objc/Object.h>
#include <objc/runtime.h>

@interface Hello : Object
+ (BOOL) check;
@end

@implementation Hello
+ (BOOL) check { return YES; }
@end

int
main (void)
{
  /* The catch type must be reachable from the exception table in the
     code hunk even when no explicit -fdata-sections was supplied.  */
  @try
    {
      @throw class_createInstance (objc_getClass ("Hello"), 0);
    }
  @catch (Hello *object)
    {
      object_dispose (object);
      return [Hello check] == NO;
    }
  return 1;
}
