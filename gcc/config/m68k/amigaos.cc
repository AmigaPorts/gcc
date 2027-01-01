/* Configuration for GNU C-compiler for m68k Amiga, running AmigaOS.
 Copyright (C) 1992, 1993, 1994, 1995, 1996, 1997, 1998, 2003
 Free Software Foundation, Inc.
 Contributed by Markus M. Wild (wild@amiga.physik.unizh.ch).
 Heavily modified by Kamil Iskra (iskra@student.uci.agh.edu.pl).

 This file is part of GCC.

 GCC is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation; either version 2, or (at your option)
 any later version.

 GCC is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with GCC; see the file COPYING.  If not, write to
 the Free Software Foundation, 59 Temple Place - Suite 330,
 Boston, MA 02111-1307, USA.  */

//work without flag_writable_strings which is not in GCC4
#define REGPARMS_68K 1
#define IN_TARGET_CODE 1

#include "config.h"
#include "system.h"
#include "coretypes.h"
#include "tm.h"
#include "rtl.h"
#include "output.h"
#include "tree.h"
#include "stringpool.h"
#include "attribs.h"
#include "flags.h"
#include "expr.h"
#include "toplev.h"
#include "tm_p.h"
#include "target.h"
#include "targhooks.h"
#include "diagnostic-core.h"
#include "langhooks.h"
#include "function.h"
#include "stor-layout.h"
#include "memmodel.h"
#include "emit-rtl.h"
#include "optabs.h"
#include "cgraph.h"
#include "config/m68k/amigaos.h"

//#define MYDEBUG 1
#ifdef MYDEBUG
#define DPRINTF(x) fprintf x;
#else
#define DPRINTF(x)
#endif

#ifdef __libnix__
/* The stack of the compilers on AmigaOS, as in driver-amigaos.cc.  They
   recurse deeply.  */
extern "C" {
unsigned long __stack = 8 * 1024 * 1024;
void __stkinit (void);
void (*__stkinit_ref) (void) = __stkinit;
}
#endif

/* TARGET_COMP_TYPE_ATTRIBUTES.  2 (nearly compatible, which the C front end
   reports as -Wcallconv-mismatch) when two function types pass an argument
   in different places, else 1.  Never 0, which would make the conversion
   an error.  An unprototyped type is called with the other type's
   arguments, as declared rather than as promoted.  */

int
amigaos_callconv_comp_type_attributes (const_tree type1, const_tree type2)
{
  if (!FUNC_OR_METHOD_TYPE_P (type1) || !FUNC_OR_METHOD_TYPE_P (type2))
    return 1;

  const_tree args1 = TYPE_ARG_TYPES (type1);
  const_tree args2 = TYPE_ARG_TYPES (type2);
  return m68k_fntypes_place_args_alike (type1, args1 ? args1 : args2,
					type2, args2 ? args2 : args1) ? 1 : 2;
}

/* Handle a saveds, entrypoint or saveallregs attribute;
 arguments as in struct attribute_spec.handler.  */
tree
amigaos_handle_type_attribute (tree *node, tree name, tree args ATTRIBUTE_UNUSED, int flags ATTRIBUTE_UNUSED, bool *no_add_attrs)
{
  tree nnn = *node;
  do
    { // while (0);
      DPRINTF((stderr, "%p with treecode %d\n", node, TREE_CODE(nnn)));
      /* type_req and fn_type_req: decl_attributes passes only function
	 types.  */
      gcc_checking_assert (FUNC_OR_METHOD_TYPE_P (nnn));
      if (is_attribute_p ("stackext", name))
	{
	  if (lookup_attribute ("interrupt", TYPE_ATTRIBUTES(nnn)))
	    {
	      error ("%<stackext%> and %<interrupt%> are mutually exclusive");
	      break;
	    }
	}
      else if (is_attribute_p ("saveds", name))
	{
	  if (flag_pic < 3)
	    {
	      warning (OPT_Wattributes, "%qs attribute is only usable with fbaserel", IDENTIFIER_POINTER(name));
	    }
	}
      else if (is_attribute_p ("entrypoint", name))
	{
	  if (lookup_attribute ("saveallregs", TYPE_ATTRIBUTES(nnn)))
	    {
	      error ("%<entrypoint%> and %<saveallregs%> are mutually exclusive");
	      break;
	    }
	}
      else if (is_attribute_p ("saveallregs", name))
	{
	  if (lookup_attribute ("entrypoint", TYPE_ATTRIBUTES(nnn)))
	    {
	      error ("%<entrypoint%> and %<saveallregs%> are mutually exclusive");
	      break;
	    }
	}
      return NULL_TREE ;
    }
  while (0);
  // error case
  *no_add_attrs = true;
  return NULL_TREE ;
}

#define AMIGA_CHIP_SECTION_NAME ".datachip"
#define AMIGA_FAST_SECTION_NAME ".datafast"
#define AMIGA_FAR_SECTION_NAME  ".datafar"

/* Implement TARGET_ASM_ASSEMBLE_VISIBILITY.  The hunk format has no symbol
   visibility, so nothing is emitted.  maybe_assemble_visibility calls this
   for any decl whose DECL_VISIBILITY is not default.  That includes the
   statics LTO partitioning promotes to hidden so another partition can
   reach them (promote_symbol in lto-partition.cc), which carry no
   attribute; warning for those would put one diagnostic per promoted
   symbol in every -flto link.  Warn only when the decl has a "visibility"
   attribute the user wrote, as the default hook does for every decl.
   Only the diagnostic changes: no directive was emitted before either, and
   "used" and "externally_visible" are not consulted here.  */

void
amigaos_assemble_visibility (tree decl, int vis ATTRIBUTE_UNUSED)
{
  if (!DECL_ARTIFICIAL (decl)
      && lookup_attribute ("visibility", DECL_ATTRIBUTES (decl)))
    warning_at (DECL_SOURCE_LOCATION (decl), OPT_Wattributes,
		"visibility attribute not supported "
		"in this configuration; ignored");
}

/* TARGET_MANGLE_DECL_ASSEMBLER_NAME.  With -mmangle-regparm, a function
   that takes an argument in a register is named after its registers, so a
   caller that disagrees with the definition fails to link instead of
   passing arguments where the callee does not look.  SAS/C names a
   __regargs function @foo; any other assignment becomes _<regs>@foo, such
   as _d0a0d1@foo.  -mregparm doesn't apply to built-in functions, so they
   keep their names, except when declared with an explicit regparm.  */

tree
amigaos_mangle_decl_assembler_name (tree decl, tree id)
{
  bool sas;
  char *regs;

  if (!flag_mangle_regparm || TREE_CODE (decl) != FUNCTION_DECL
      || (fndecl_built_in_p (decl)
	  && !m68k_explicit_regs_p (TREE_TYPE (decl))))
    return id;
  regs = m68k_fntype_arg_regs (TREE_TYPE (decl), &sas);
  if (!regs)
    return id;
  const char *name = IDENTIFIER_POINTER (id);
  /* Not in get_identifier's argument, which it evaluates twice.  */
  const char *mangled;
  if (sas)
    mangled = ACONCAT (("@", name, NULL));
  else
    mangled = ACONCAT (("_", regs, "@", name, NULL));
  id = get_identifier (mangled);
  free (regs);
  return id;
}

/* The libcalls that convert between long long and floats or doubles.

   Without the 68881 they are libgcc's assembly functions, which take the
   long long, float or double in d0, or d0/d1.  The vasm target does not
   link libgcc, and keeps the functions with stack arguments.

   With the 68881 they are libgcc's C functions, with stack arguments.
   __floatdidf and __floatundidf return the exact integer in fp0, in
   extended precision.  With -fexcess-precision=standard a long long
   converted to double has to be rounded to double, so their _rounded
   versions store and reload it.  The conversions to float already round.
   The _rounded functions are in the 68020 multilibs with the 68881, the
   only ones a program with the 68881 links: t-amigaos has none for the
   68000, and gas takes no FPU instruction for it.  Only the testsuite gets
   -m68000 -m68881, adding -m68000 to a board's -m68020-60 -m68881, and the
   driver then links those multilibs.

   The flags are per function: lto1 defaults to -fexcess-precision=fast
   while the functions keep the standard that -std=c11 implied, and the
   optimize attribute can change either.  So the libcalls are chosen when
   the current function changes, not once at init.  */

enum
{
  DI_CONV_NO_LIBCALLS = -2,	/* the libcalls don't exist yet */
  DI_CONV_NOT_CHOSEN = -1,	/* since the libcalls were last reset */
  DI_CONV_REGS,
  DI_CONV_68881,
  DI_CONV_68881_ROUNDED
};

static int amigaos_di_conv = DI_CONV_NO_LIBCALLS;

/* TARGET_INIT_LIBFUNCS.  */

void
amigaos_init_libfuncs (void)
{
  amigaos_di_conv = DI_CONV_NOT_CHOSEN;

  /* The integer helpers take their arguments in registers, 32-bit ones in
     d0 and d1 and 64-bit ones in d0/d1 and a0/a1.  They have the names
     -mmangle-regparm gives such functions, so that they can't be confused
     with the ones that take them on the stack, which C libraries and
     assembly code define and call too.  They are libgcc's, which the vasm
     target does not link.

     The 68000 and 68010 have one 32-bit divide helper for a / b, a % b and
     both at once.  From the 68020 on, divmodsi4 takes precedence.  */
#ifndef TARGET_AMIGAOS_VASM
  set_optab_libfunc (smul_optab, SImode, "@__mulsi3");
  set_optab_libfunc (sdivmod_optab, SImode, "@__divmodsi4");
  set_optab_libfunc (udivmod_optab, SImode, "@__udivmodsi4");
  set_optab_libfunc (sdiv_optab, SImode, "@__divmodsi4");
  set_optab_libfunc (udiv_optab, SImode, "@__udivmodsi4");
  set_optab_libfunc (smod_optab, SImode, NULL);
  set_optab_libfunc (umod_optab, SImode, NULL);

  set_optab_libfunc (smul_optab, DImode, "_d0a0@__muldi3");
  set_optab_libfunc (sdiv_optab, DImode, "_d0a0@__divdi3");
  set_optab_libfunc (udiv_optab, DImode, "_d0a0@__udivdi3");
  set_optab_libfunc (smod_optab, DImode, "_d0a0@__moddi3");
  set_optab_libfunc (umod_optab, DImode, "_d0a0@__umoddi3");

  /* The 64-bit shifts, which are calls only where gcc optimizes for size,
     take the number of bits in a0.  */
  set_optab_libfunc (ashl_optab, DImode, "_d0a0@__ashldi3");
  set_optab_libfunc (ashr_optab, DImode, "_d0a0@__ashrdi3");
  set_optab_libfunc (lshr_optab, DImode, "_d0a0@__lshrdi3");

  /* The bit counts take their argument in d0, or d0/d1.  */
  set_optab_libfunc (clz_optab, SImode, "@__clzsi2");
  set_optab_libfunc (ctz_optab, SImode, "@__ctzsi2");
  set_optab_libfunc (ffs_optab, SImode, "@__ffssi2");
  set_optab_libfunc (clrsb_optab, SImode, "@__clrsbsi2");
  set_optab_libfunc (popcount_optab, SImode, "@__popcountsi2");
  set_optab_libfunc (parity_optab, SImode, "@__paritysi2");
  set_optab_libfunc (clz_optab, DImode, "_d0@__clzdi2");
  set_optab_libfunc (ctz_optab, DImode, "_d0@__ctzdi2");
  set_optab_libfunc (ffs_optab, DImode, "_d0@__ffsdi2");
  set_optab_libfunc (clrsb_optab, DImode, "_d0@__clrsbdi2");
  set_optab_libfunc (popcount_optab, DImode, "_d0@__popcountdi2");
  set_optab_libfunc (parity_optab, DImode, "_d0@__paritydi2");

  /* The soft-float compares take floats in d0 and d1, and doubles in d0/d1
     and a0/a1.  Without a function for > and >=, prepare_float_lib_cmp swaps
     the operands and calls the function for < and <=.  */
  set_optab_libfunc (eq_optab, SFmode, "_d0d1@__eqsf2");
  set_optab_libfunc (ne_optab, SFmode, "_d0d1@__eqsf2");
  set_optab_libfunc (lt_optab, SFmode, "_d0d1@__lesf2");
  set_optab_libfunc (le_optab, SFmode, "_d0d1@__lesf2");
  set_optab_libfunc (gt_optab, SFmode, NULL);
  set_optab_libfunc (ge_optab, SFmode, NULL);
  set_optab_libfunc (unord_optab, SFmode, "_d0d1@__unordsf2");

  set_optab_libfunc (eq_optab, DFmode, "_d0a0@__eqdf2");
  set_optab_libfunc (ne_optab, DFmode, "_d0a0@__eqdf2");
  set_optab_libfunc (lt_optab, DFmode, "_d0a0@__ledf2");
  set_optab_libfunc (le_optab, DFmode, "_d0a0@__ledf2");
  set_optab_libfunc (gt_optab, DFmode, NULL);
  set_optab_libfunc (ge_optab, DFmode, NULL);
  set_optab_libfunc (unord_optab, DFmode, "_d0a0@__unorddf2");

  /* libgcc's soft-float arithmetic takes floats in d0 and d1, and doubles in
     d0/d1 and d2/d3, as the system's math libraries do.  */
  set_optab_libfunc (add_optab, SFmode, "_d0d1@__addsf3");
  set_optab_libfunc (sub_optab, SFmode, "_d0d1@__subsf3");
  set_optab_libfunc (smul_optab, SFmode, "_d0d1@__mulsf3");
  set_optab_libfunc (sdiv_optab, SFmode, "_d0d1@__divsf3");

  set_optab_libfunc (add_optab, DFmode, "_d0d2@__adddf3");
  set_optab_libfunc (sub_optab, DFmode, "_d0d2@__subdf3");
  set_optab_libfunc (smul_optab, DFmode, "_d0d2@__muldf3");
  set_optab_libfunc (sdiv_optab, DFmode, "_d0d2@__divdf3");

  /* The conversions between 32-bit integers, floats and doubles take their
     argument in d0, or d0/d1.  */
  set_conv_libfunc (sfloat_optab, SFmode, SImode, "@__floatsisf");
  set_conv_libfunc (ufloat_optab, SFmode, SImode, "@__floatunsisf");
  set_conv_libfunc (sfloat_optab, DFmode, SImode, "@__floatsidf");
  set_conv_libfunc (ufloat_optab, DFmode, SImode, "@__floatunsidf");
  set_conv_libfunc (sfix_optab, SImode, SFmode, "_d0@__fixsfsi");
  set_conv_libfunc (ufix_optab, SImode, SFmode, "_d0@__fixunssfsi");
  set_conv_libfunc (sfix_optab, SImode, DFmode, "_d0@__fixdfsi");
  set_conv_libfunc (ufix_optab, SImode, DFmode, "_d0@__fixunsdfsi");
  set_conv_libfunc (sext_optab, DFmode, SFmode, "_d0@__extendsfdf2");
  set_conv_libfunc (trunc_optab, SFmode, DFmode, "_d0@__truncdfsf2");
#endif
}

/* TARGET_EXPAND_DIVMOD_LIBFUNC.  The divmod libcalls return the quotient
   in d0 and the remainder in d1, the high and low words of a DImode
   value.  */

void
amigaos_expand_divmod_libfunc (rtx libfunc, machine_mode mode, rtx op0,
			       rtx op1, rtx *quot_p, rtx *rem_p)
{
  gcc_assert (mode == SImode);

  rtx libval = emit_library_call_value (libfunc, NULL_RTX, LCT_CONST, DImode,
					op0, SImode, op1, SImode);

  *quot_p = simplify_gen_subreg (SImode, libval, DImode, 0);
  *rem_p = simplify_gen_subreg (SImode, libval, DImode, 4);
}

/* TARGET_SET_CURRENT_FUNCTION.  */

void
amigaos_set_current_function (tree)
{
  int conv = DI_CONV_68881;

  if (!TARGET_68881)
    {
#ifndef TARGET_AMIGAOS_VASM
      conv = DI_CONV_REGS;
#endif
    }
  else if (flag_excess_precision == EXCESS_PRECISION_STANDARD
	   && !flag_unsafe_math_optimizations)
    conv = DI_CONV_68881_ROUNDED;

  if (amigaos_di_conv == DI_CONV_NO_LIBCALLS || conv == amigaos_di_conv)
    return;
  amigaos_di_conv = conv;

  bool regs = conv == DI_CONV_REGS;
  bool rounded = conv == DI_CONV_68881_ROUNDED;
  set_conv_libfunc (sfloat_optab, DFmode, DImode,
		    regs ? "_d0@__floatdidf"
		    : rounded ? "__floatdidf_rounded" : "__floatdidf");
  set_conv_libfunc (ufloat_optab, DFmode, DImode,
		    regs ? "_d0@__floatundidf"
		    : rounded ? "__floatundidf_rounded" : "__floatundidf");
  set_conv_libfunc (sfloat_optab, SFmode, DImode,
		    regs ? "_d0@__floatdisf" : "__floatdisf");
  set_conv_libfunc (ufloat_optab, SFmode, DImode,
		    regs ? "_d0@__floatundisf" : "__floatundisf");
  set_conv_libfunc (sfix_optab, DImode, DFmode,
		    regs ? "_d0@__fixdfdi" : "__fixdfdi");
  set_conv_libfunc (ufix_optab, DImode, DFmode,
		    regs ? "_d0@__fixunsdfdi" : "__fixunsdfdi");
  set_conv_libfunc (sfix_optab, DImode, SFmode,
		    regs ? "_d0@__fixsfdi" : "__fixsfdi");
  set_conv_libfunc (ufix_optab, DImode, SFmode,
		    regs ? "_d0@__fixunssfdi" : "__fixunssfdi");
}

/* TARGET_LIBC_HAS_FUNCTION.  The sin and cos of the same argument become
   one call to sincos, as in glibc, which every runtime but ixemul has: its
   sincos is the one of mathieeedoubtrans.library, with other arguments.
   Not cexp, which also computes an exponential: ixemul has none, and
   neither libnix nor clib2 has cexpl.  */

bool
amigaos_libc_has_function (enum function_class fn_class, tree type)
{
  const char *crt = amigaos_crt ? amigaos_crt : "newlib";

  if (fn_class == function_sincos)
    return strcmp (crt, "ixemul") != 0;
  return (fn_class != function_c99_math_complex
	  && default_libc_has_function (fn_class, type));
}

/* ASM_OUTPUT_LABELREF.  A name mangled by -mmangle-regparm already has
   its prefix, and gas takes the @ in it only in quotes.  */

void
amigaos_output_labelref (FILE *file, const char *name)
{
  if (!strchr (name, '@'))
    asm_fprintf (file, "%U%s", name);
#ifdef TARGET_AMIGAOS_VASM
  else
    fputs (name, file);
#else
  else
    fprintf (file, "\"%s\"", name);
#endif
}

/* The name of the stack entry of function DECL: its assembler name without
   what -mmangle-regparm put in front of it.  NULL if DECL needs none: it
   is local, or takes no argument in a register.  */

static const char *
amigaos_stack_entry_name (tree decl)
{
  if (!flag_regparm_stack_entry || !TREE_PUBLIC (decl))
    return NULL;
  const char *name = IDENTIFIER_POINTER (DECL_ASSEMBLER_NAME (decl));
  const char *at = name[0] == '*' ? NULL : strchr (name, '@');
  return at ? at + 1 : NULL;
}

/* Make NAME, another label of DECL, as visible to the linker as DECL.  */

static void
amigaos_export_label (FILE *file, tree decl, const char *name)
{
  if (DECL_WEAK (decl))
    ASM_WEAKEN_LABEL (file, name);
  else
    targetm.asm_out.globalize_label (file, name);
}

/* ASM_OUTPUT_DEF_FROM_DECLS.  An alias of a function with a stack entry
   has one too.  */

void
amigaos_output_def_from_decls (FILE *file, tree decl, tree target)
{
  ASM_OUTPUT_DEF (file, IDENTIFIER_POINTER (DECL_ASSEMBLER_NAME (decl)),
		  IDENTIFIER_POINTER (target));

  if (TREE_CODE (decl) != FUNCTION_DECL)
    return;
  symtab_node *node = symtab_node::get_for_asmname (target);
  const char *stack_name = amigaos_stack_entry_name (decl);
  if (!node || TREE_CODE (node->decl) != FUNCTION_DECL || !stack_name)
    return;
  const char *target_name = amigaos_stack_entry_name (node->decl);
  if (target_name && m68k_stack_entry_p (node->decl, false))
    {
      amigaos_export_label (file, decl, stack_name);
      ASM_OUTPUT_DEF (file, stack_name, target_name);
    }
}

/* ASM_DECLARE_FUNCTION_NAME.  With -mmangle-regparm, a public function
   without arguments that would take them in registers keeps its name, so
   that calls to it from any code agree, and is also labelled @name, which
   SAS/C calls a __regargs function without arguments.  A function without
   arguments is called the same way either way.

   With -mregparm-stack-entry, a public function that takes arguments in
   registers is also callable with all of them on the stack, by the name it
   has without -mmangle-regparm.  The code at that label loads the registers
   and falls through.  */

void
amigaos_declare_function_name (FILE *file, const char *name, tree decl)
{
  const char *stack_name = amigaos_stack_entry_name (decl);
  if (stack_name && m68k_stack_entry_p (decl, true))
    {
      amigaos_export_label (file, decl, stack_name);
      ASM_OUTPUT_LABEL (file, stack_name);
      m68k_output_stack_entry (file, decl);
    }

  if (flag_mangle_regparm && TREE_PUBLIC (decl) && name[0] != '*'
      && !strchr (name, '@'))
    {
      tree fntype = TREE_TYPE (decl);
      tree args = TYPE_ARG_TYPES (fntype);

      if (args && TREE_VALUE (args) == void_type_node
	  && m68k_fntype_regparm_p (fntype))
	{
	  const char *at = ACONCAT (("@", name, NULL));

	  amigaos_export_label (file, decl, at);
	  ASM_OUTPUT_LABEL (file, at);
	}
    }
  ASM_OUTPUT_FUNCTION_LABEL (file, name, decl);
}

void
amigaos_insert_attribute (tree decl, tree * attr)
{
  m68k_note_declaration (decl);

  /* entrypoint, saveallregs and saveds change what the prologue does, but
     not the function type as identical code folding compares it, so it
     would merge such a function with a normal one that has the same
     body.  */
  if (TREE_CODE (decl) == FUNCTION_DECL
      && (lookup_attribute ("entrypoint", *attr)
	  || lookup_attribute ("saveallregs", *attr)
	  || lookup_attribute ("saveds", *attr)
	  || lookup_attribute ("entrypoint", TYPE_ATTRIBUTES (TREE_TYPE (decl)))
	  || lookup_attribute ("saveallregs", TYPE_ATTRIBUTES (TREE_TYPE (decl)))
	  || lookup_attribute ("saveds", TYPE_ATTRIBUTES (TREE_TYPE (decl))))
      && !lookup_attribute ("no_icf", *attr))
    *attr = tree_cons (get_identifier ("no_icf"), NULL_TREE, *attr);

  /* A function has a stack entry only while it is public, and code folding
     can make a public function an alias of a local one.  */
  if (flag_regparm_stack_entry && TREE_CODE (decl) == FUNCTION_DECL
      && TREE_PUBLIC (decl) && !DECL_IS_UNDECLARED_BUILTIN (decl)
      && TYPE_ARG_TYPES (TREE_TYPE (decl))
      && TREE_VALUE (TYPE_ARG_TYPES (TREE_TYPE (decl))) != void_type_node
      && !lookup_attribute ("no_icf", *attr))
    *attr = tree_cons (get_identifier ("no_icf"), NULL_TREE, *attr);
}

/* Handle a chip, fast or far attribute; arguments as in struct
   attribute_spec.handler.  They place a variable in a section, as the
   section attribute does, and like it they require a declaration: one
   after the '*' of "int * __far p;" is handed on to p.  */

tree
amigaos_handle_section_attribute (tree *node, tree name,
				  tree args ATTRIBUTE_UNUSED,
				  int flags ATTRIBUTE_UNUSED,
				  bool *no_add_attrs)
{
  tree decl = *node;
  const char *section_name;

  *no_add_attrs = true;

  /* Only a warning, so that SAS/C declarations such as
     "extern __far void f (void);" keep compiling.  */
  if (TREE_CODE (decl) == FUNCTION_DECL)
    {
      warning (OPT_Wattributes, "%qE attribute only applies to data", name);
      return NULL_TREE;
    }

  if (!VAR_P (decl))
    {
      error_at (DECL_SOURCE_LOCATION (decl),
		"%qE attribute only applies to variables with static "
		"storage duration", name);
      return NULL_TREE;
    }

  if (!TREE_STATIC (decl) && !DECL_EXTERNAL (decl))
    {
      error_at (DECL_SOURCE_LOCATION (decl),
		"%qE attribute cannot be specified for local variables", name);
      return NULL_TREE;
    }

  if (is_attribute_p ("chip", name))
    section_name = AMIGA_CHIP_SECTION_NAME;
  else if (is_attribute_p ("fast", name))
    section_name = AMIGA_FAST_SECTION_NAME;
  else if (is_attribute_p ("far", name))
    section_name = AMIGA_FAR_SECTION_NAME;
  else
    gcc_unreachable ();

  /* The attributes of one declaration must agree ("int __far __chip x;").
     A previous declaration is not compared: the variable gets the section
     of its last declaration that has one.  */
  const char *old_section_name = DECL_SECTION_NAME (decl);
  if (old_section_name && strcmp (old_section_name, section_name) != 0)
    {
      error ("%qE attribute conflicts with section %qs of %q+D", name,
	     old_section_name, decl);
      return NULL_TREE;
    }

  if (!DECL_SECTION_NAME (decl))
    set_decl_section_name (decl, section_name);
  *no_add_attrs = false;
  return NULL_TREE;
}

/* Constructors and destructors with a priority.  The startup code walks
   __CTOR_LIST__ backwards and __DTOR_LIST__ forwards, as crtstuff does
   with .ctors and .dtors, and the linker script sorts the .list_*
   sections by name.  Naming the section after MAX_INIT_PRIORITY minus
   the priority, zero padded, therefore orders the entries the way ELF
   gets them from .ctors.NNNNN: the default-priority list first, then
   decreasing priority numbers, so the backward walk runs the lowest
   numbers first and the default ones last, and the forward walk of the
   destructors reverses that.  */

static section *
amigaos_cdtor_section (int priority, bool constructor_p)
{
  char buf[40];

  sprintf (buf, ".list___%s_LIST__.%.5u", constructor_p ? "CTOR" : "DTOR",
	   MAX_INIT_PRIORITY - priority);
  return get_section (buf, SECTION_WRITE, NULL);
}

void
amigaos_asm_out_constructor (rtx symbol, int priority)
{
  if (priority == DEFAULT_INIT_PRIORITY)
    assemble_addr_to_section (symbol, ctors_section);
  else
    assemble_addr_to_section (symbol, amigaos_cdtor_section (priority, true));
}

void
amigaos_asm_out_destructor (rtx symbol, int priority)
{
  if (priority == DEFAULT_INIT_PRIORITY)
    assemble_addr_to_section (symbol, dtors_section);
  else
    assemble_addr_to_section (symbol, amigaos_cdtor_section (priority, false));
}

/* Implement TARGET_FUNCTION_VALUE.  With an FPU, a float or double comes
   back in fp0.  With -mfp-ret-also-in-d0, the function being compiled
   returns it in d0 (d0/d1 for a double) too, where GCC 2.95 returned it
   on AmigaOS and where soft-float code reads it, so that a library built
   for an FPU can serve both kinds of callers.  A call still reads only
   fp0.  */
rtx
amigaos_function_value (const_tree type,
			const_tree fn_decl_or_type ATTRIBUTE_UNUSED,
			bool outgoing)
{
  machine_mode mode = TYPE_MODE (type);
  rtx value = m68k_libcall_value (mode);

  if (outgoing && flag_fp_ret_also_in_d0 && TARGET_68881
      && (mode == SFmode || mode == DFmode))
    return gen_rtx_PARALLEL (mode,
			     gen_rtvec (2,
					gen_rtx_EXPR_LIST (VOIDmode, value,
							   const0_rtx),
					gen_rtx_EXPR_LIST (VOIDmode,
							   gen_rtx_REG (mode, D0_REG),
							   const0_rtx)));
  return value;
}

/* Output assembly to switch to section NAME with attribute FLAGS.  */
#ifndef TARGET_AMIGAOS_VASM
extern void
amiga_named_section (const char *name, unsigned int flags ATTRIBUTE_UNUSED, tree decl )
{
  // put startup/exit into .text - otherwise stabs for DTOR will fail
  if (0 == strncmp (".text.startup", name, 13) || 0 == strncmp (".text.exit", name, 10))
    name = ".text";

  if (0 == strncmp(".data", name, 5) && (!DECL_INITIAL (decl) || initializer_zerop (DECL_INITIAL (decl))))
    {
      extern section * in_section;
      fprintf (asm_out_file, "\t.section .bss%s\n", name + 5);
      in_section = NULL;
    }
//  else if (0 == strncmp(".section ", name, 8) || 0 == strncmp(".text", name, 5) || 0 == strncmp(".data", name, 5) || 0 == strncmp(".bss", name, 4))
//    fprintf (asm_out_file, "\t%s\n", name);
  else
    fprintf (asm_out_file, "\t.section %s\n", name);
}
#else
extern void
amiga_named_section (const char *name, unsigned int flags, tree decl ATTRIBUTE_UNUSED)
  {
    if (0 == strncmp(".text", name, 5))
      name = ".text,code";

    if (0 == strncmp("section ", name, 8))
      {
	fprintf (asm_out_file, "\t%s\n", name);
      }
    else
      {
	if (0 == strncmp(".data", name, 5) && (!DECL_INITIAL (decl) || initializer_zerop (DECL_INITIAL (decl))))
	  {
	  if (0 == strncmp(".data_chip", name, 10))
	    {
	      fprintf (asm_out_file, "\tsection .bss_chip,bss,chip\n");
	    }
	  else
	    {
	      fprintf (asm_out_file, "\tsection .bss%s%s,bss\n", name[5]==0 ? "" : "_", name + 5);
	    }
	  }
	else
	  {
	    if (0 == strncmp(".datafar", name, 8))
	      {
		fprintf (asm_out_file, "\tsection .data_far,data\n");
	      }
	    else if (0 == strncmp(".datachip", name, 9))
	      {
		fprintf (asm_out_file, "\tsection .data_chip,data,chip\n");
	      }
	    else if (0 == strncmp(".bsschip", name, 8))
	      {
		fprintf (asm_out_file, "\tsection .bss_chip,bss,chip\n");
	      }
	    else
	      {
		fprintf (asm_out_file, "\tsection %s\n", name);
	      }
	  }
      }
  }
#endif


/* Whether the current function loads its own a4 in the prologue and gives
   the caller's back in the epilogue: __saveds, -mrestore-a4 and
   -malways-restore-a4 under -fbaserel, -fbaserel32, -resident or
   -resident32.  A resident program's startup code keeps each instance's
   a4 in its task's tc_TrapData, where ___restore_a4 finds it.  */

bool
amigaos_restores_a4_p (void)
{
  if (flag_pic < 3)
    return false;
  tree attrs = TYPE_ATTRIBUTES (TREE_TYPE (current_function_decl));
  return lookup_attribute ("saveds", attrs) || AMIGAOS_RESTORE_A4;
}

void
amigaos_restore_a4 (void)
  {
    if (amigaos_restores_a4_p ())
      {
	rtx a4 = gen_rtx_ASM_INPUT_loc(VOIDmode, "\tjsr ___restore_a4", DECL_SOURCE_LOCATION (current_function_decl));
	a4->volatil = 1;
	emit_insn(a4);
      }
  }

int amiga_is_far_symbol(const_rtx x)
{
	if (GET_CODE(x) != SYMBOL_REF)
		return 0;

	tree decl = SYMBOL_REF_DECL(x);
	if (!decl)
		return 0;

	if (decl && (decl->base.code == VAR_DECL || decl->base.code == CONST_DECL) && DECL_SECTION_NAME(decl))
		return 1;

	return 0;
}


section *
amiga_select_section (tree decl, int reloc ATTRIBUTE_UNUSED,
		    unsigned HOST_WIDE_INT align ATTRIBUTE_UNUSED)
{
  if (decl->base.code == VAR_DECL)
    {
      if (decl->base.constant_flag || decl->base.readonly_flag || TREE_READONLY (decl))
      	return text_section;

      char const * secname = DECL_SECTION_NAME(decl);
      if (secname == 0)
	{
	  tree type = decl->decl_minimal.common.typed.type;

	  /* Fixed array traversal: properly check the elements and qualifiers */
	  if (type && type->base.code == ARRAY_TYPE)
	    {
	      tree elem = type->typed.type;
	      /* TYPE_READONLY is the type-node form of the same flag; TREE_READONLY
		 asserts a non-type node and aborts under --enable-checking.  */
	      if (elem && (type->base.readonly_flag || TYPE_READONLY (elem)))
		return text_section;
	    }

	  if (type && type->base.readonly_flag)
	    return text_section;

	  return data_section;
	}
    }

  return default_select_section (decl, reloc, align);
}
