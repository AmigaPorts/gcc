/* Plain libobjc must provide allocation and synchronization even when
   the program does not link the MorphOS OB framework.  */
/* { dg-do link { target powerpc-*-morphos* } } */
/* { dg-options "-fobjc-exceptions -mbaserel32" } */

#include <objc/Object.h>
#include <objc/runtime.h>

@interface Counter : Object
{
  int value;
}
- (int) increment;
@end
@implementation Counter
- (int) increment
{
  @synchronized (self)
    {
      return ++value;
    }
}
@end

int
main (void)
{
  id obj = class_createInstance (objc_getClass ("Counter"), 0);
  if (!obj || [obj increment] != 1)
    return 1;
  id copy = object_copy (obj, 0);
  if (!copy || [copy increment] != 2)
    return 2;
  object_dispose (copy);
  object_dispose (obj);
  return 0;
}
