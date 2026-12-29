/* { dg-do link { target powerpc-*-warpos* } } */
/* { dg-options "-O2 -std=gnu11" } */

/* Taking the address of a nested function pulls __trampoline_setup
   from libgcc into the Hunk executable.  */
int
main (int argc, char **argv)
{
  int add (int n) { return argc + n; }
  int (*volatile fn) (int) = add;
  return fn (-argc);
}
