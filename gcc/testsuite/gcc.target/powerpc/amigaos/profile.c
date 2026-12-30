/* A profiled function needs _mcount from the selected C runtime.
   clib2 and clib4 supply it in libprofile.  */
/* { dg-do link } */
/* { dg-options "-pg" } */

int
main (void)
{
  return 0;
}
