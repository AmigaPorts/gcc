/* { dg-do compile { target powerpc-*-warpos* } } */
/* { dg-options "-mbaserel32" } */
/* { dg-error "WarpOS does not support DREL addressing" "" { target *-*-* } 0 } */

/* The WarpOS assembler cannot encode the MorphOS r13 relocations.  */
extern int value;

int *
get_value (void)
{
  return &value;
}
