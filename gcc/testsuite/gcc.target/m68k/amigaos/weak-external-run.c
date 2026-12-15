/* { dg-do run } */
/* { dg-additional-sources "weak-external-lib.c" } */
/* { dg-skip-if "only a4 reaches the data of a resident program" { *-*-* } { "-resident*" } } */
/* A weak external symbol that nothing defines is at 0, however data and
   functions are addressed, and one that weak-external-lib.c defines is
   there.  */

extern void abort (void);

#define NOIPA [[gnu::noipa]]

struct s { long a, b; };

[[gnu::weak]] extern long no_var, var;
[[gnu::weak]] extern struct s no_struct, a_struct;
[[gnu::weak]] extern long no_array[], array[];
[[gnu::weak]] extern void no_func (void), func (void);
[[gnu::weak]] extern long no_value (long), value (long);
[[gnu::weakref ("no_var2")]] static long no_ref;
[[gnu::weakref ("var2")]] static long ref;

/* Each reads, writes or calls the symbol if it is there.  */
#define TEST(SUFFIX, VAR, STRUCT, ARRAY, FUNC, VALUE, REF)		\
NOIPA long get##SUFFIX (void) { return &VAR ? VAR : -1; }		\
NOIPA void *addr##SUFFIX (void) { return &VAR; }			\
NOIPA void set##SUFFIX (long v) { if (&VAR) VAR = v; }			\
NOIPA long member##SUFFIX (void) { return &STRUCT ? STRUCT.b : -1; }	\
NOIPA void add##SUFFIX (void) { if (&STRUCT) STRUCT.b += 5; }		\
NOIPA long elem##SUFFIX (int i) { return ARRAY ? ARRAY[i] : -1; }	\
NOIPA void call##SUFFIX (void) { if (FUNC) FUNC (); }			\
NOIPA long result##SUFFIX (void) { return VALUE ? VALUE (1) + 1 : -1; }	\
NOIPA void *faddr##SUFFIX (void) { return (void *) FUNC; }		\
NOIPA long deref##SUFFIX (void) { return &REF ? REF : -1; }

TEST (_undef, no_var, no_struct, no_array, no_func, no_value, no_ref)
TEST (_def, var, a_struct, array, func, value, ref)

int
main (void)
{
  if (get_undef () != -1 || addr_undef () || member_undef () != -1
      || elem_undef (1) != -1 || result_undef () != -1 || faddr_undef ()
      || deref_undef () != -1)
    abort ();
  set_undef (1);
  add_undef ();
  call_undef ();

  if (get_def () != 10 || !addr_def () || member_def () != 21
      || elem_def (1) != 31 || result_def () != 42 || !faddr_def ()
      || deref_def () != 50)
    abort ();
  set_def (11);
  add_def ();
  call_def ();
  if (get_def () != 12 || member_def () != 26)
    abort ();
  return 0;
}
