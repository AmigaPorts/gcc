/* { dg-do compile } */
/* { dg-skip-if "arguments are in registers" { *-*-* } { "-mregparm*" "-msasregparm" } } */
/* { dg-options "-O2 -m68000 -fomit-frame-pointer -fcall-saved-a0" } */

/* CALL_GET has to restore a0 before it jumps to GET, so the argument must not
   be there.  */

int r;

static int __attribute__ ((noinline, noclone))
get (int *p)
{
  r++;
  return *p;
}

int
call_get (int *p)
{
  return get (p + 1);
}

/* { dg-final { scan-assembler {move\.l \(?4[,(]%?sp\)?,%?a|move\.l 4\(%?sp\),} } } */
/* { dg-final { scan-assembler-not {lea [^\n]*,%?a0\n[^\n]*(jra|jmp|jsr|bra)} } } */
