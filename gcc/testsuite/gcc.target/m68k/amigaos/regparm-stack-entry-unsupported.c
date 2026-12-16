/* { dg-do compile } */
/* { dg-options "-m68020 -mregparm -mregparm-stack-entry -mrtd -flto" } */
/* -mrtd would pop too little for a stack caller, and the linker can't see
   the stack entries of an LTO object.  */

long f (long a) { return a; }

/* { dg-error "'-mregparm-stack-entry' is not supported with '-mrtd'" "" { target *-*-* } 0 } */
/* { dg-error "'-mregparm-stack-entry' is not supported with '-flto'" "" { target *-*-* } 0 } */
