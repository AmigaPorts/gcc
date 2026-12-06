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
#include "diagnostic-core.h"
#include "langhooks.h"
#include "function.h"
#include "stor-layout.h"
#include "memmodel.h"
#include "optabs.h"
#include "config/m68k/amigaos.h"

//#define MYDEBUG 1
#ifdef MYDEBUG
#define DPRINTF(x) fprintf x;
#else
#define DPRINTF(x)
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

/* Return zero if the attributes on TYPE1 and TYPE2 are incompatible,
 one if they are compatible, and two if they are nearly compatible
 (which causes a warning to be generated). */

/* Not registered as TARGET_COMP_TYPE_ATTRIBUTES, and not to be: it returns
   0, which C makes an incompatible-pointer-types error.  AmigaOS uses
   amigaos_callconv_comp_type_attributes.  */
int
amigaos_comp_type_attributes (const_tree type1, const_tree type2)
{
  DPRINTF((stderr, "m68k_comp_type_attributes\n"));
  tree attrs1 = TYPE_ATTRIBUTES(type1);

  tree chip1 = lookup_attribute("chip", attrs1);
  tree fast1 = lookup_attribute("fast", attrs1);
  tree far1 = lookup_attribute("far", attrs1);

  tree attrs2 = TYPE_ATTRIBUTES(type2);

  tree chip2 = lookup_attribute("chip", attrs2);
  tree fast2 = lookup_attribute("fast", attrs2);
  tree far2 = lookup_attribute("far", attrs2);

  if (chip1)
    return chip2 && !fast2 && !far2;

  if (fast1)
    return !chip2 && fast2 && !far2;

  if (far1)
    return !chip2 && !fast2 && far2;

  return !chip2 && !fast2 && !far2;
}
/* end-GG-local */

/* Handle a regparm, stkparm, saveds attribute;
 arguments as in struct attribute_spec.handler.  */
tree
amigaos_handle_type_attribute (tree *node, tree name, tree args ATTRIBUTE_UNUSED, int flags ATTRIBUTE_UNUSED, bool *no_add_attrs)
{
  tree nnn = *node;
  do
    { // while (0);
      DPRINTF((stderr, "%p with treecode %d\n", node, TREE_CODE(nnn)));
      if (TREE_CODE (nnn) == FUNCTION_DECL || TREE_CODE (nnn) == FUNCTION_TYPE || TREE_CODE (nnn) == METHOD_TYPE)
	{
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
	  else
	    {
	      warning (OPT_Wattributes, "%qs attribute only applies to data", IDENTIFIER_POINTER(name));
	      /* chip, far and fast on a function are only warned about;
		 amigaos_insert_attribute skips the function.  */
	      break;
	    }
	}
      else
	{
	  if (is_attribute_p ("chip", name) || is_attribute_p ("fast", name) || is_attribute_p ("far", name))
	    {
	      /* These place a variable in a section, so they mean nothing
		 on a type.  The C parser gives a type the attributes that
		 follow the closing brace of a struct, union or enum
		 definition, as in "struct S { ... } __far v;", and those
		 of a pointer declarator, as in "int * __far p;": in both
		 the variable would quietly stay where it was.  */
	      if (TYPE_P (nnn))
		{
		  if (warning (OPT_Wattributes,
			       "%qE attribute ignored on type %qT",
			       name, nnn))
		    inform (input_location,
			    "it applies only to variables: write it before "
			    "the type or after the variable name");
		  break;
		}
	    }
	  else
	    {
	      warning (OPT_Wattributes, "%qs attribute only applies to functions", IDENTIFIER_POINTER(name));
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
   as _d0a0d1@foo.  Calls to builtins use the stack whatever the options,
   so a builtin keeps its name.  */

tree
amigaos_mangle_decl_assembler_name (tree decl, tree id)
{
  bool sas;
  char *regs;

  if (!flag_mangle_regparm || TREE_CODE (decl) != FUNCTION_DECL
      || fndecl_built_in_p (decl))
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

/* With the 68881, libgcc's __floatdidf and __floatundidf return the exact
   integer in fp0, in extended precision.  With -fexcess-precision=standard
   a long long converted to double has to be rounded to double, so their
   _rounded versions store and reload it.  The conversions to float already
   round.  The _rounded functions are in the 68020 multilibs with the 68881,
   the only ones a program with the 68881 links: t-amigaos has none for the
   68000, and gas takes no FPU instruction for it.  Only the testsuite gets
   -m68000 -m68881, adding -m68000 to a board's -m68020-60 -m68881, and the
   driver then links those multilibs.

   The flags are per function: lto1 defaults to -fexcess-precision=fast
   while the functions keep the standard that -std=c11 implied, and the
   optimize attribute can change either.  So the libcalls are chosen when
   the current function changes, not once at init.  -1 means not chosen
   since the libcalls were last reset, -2 that they don't exist yet.  */

static int amigaos_floatdidf_rounded = -2;

/* TARGET_INIT_LIBFUNCS.  */

void
amigaos_init_libfuncs (void)
{
  amigaos_floatdidf_rounded = -1;

  /* One call for a / b and a % b, which the 68000 and 68010 otherwise
     divide twice for.  From the 68020 on, divmodsi4 takes precedence.
     The helpers are libgcc's, which the vasm target does not link.  */
#ifndef TARGET_AMIGAOS_VASM
  set_optab_libfunc (sdivmod_optab, SImode, "__amigaos_divmodsi4");
  set_optab_libfunc (udivmod_optab, SImode, "__amigaos_udivmodsi4");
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
  int rounded = (TARGET_68881
		 && flag_excess_precision == EXCESS_PRECISION_STANDARD
		 && !flag_unsafe_math_optimizations);

  if (amigaos_floatdidf_rounded == -2
      || rounded == amigaos_floatdidf_rounded)
    return;
  amigaos_floatdidf_rounded = rounded;
  set_conv_libfunc (sfloat_optab, DFmode, DImode,
		    rounded ? "__floatdidf_rounded" : "__floatdidf");
  set_conv_libfunc (ufloat_optab, DFmode, DImode,
		    rounded ? "__floatundidf_rounded" : "__floatundidf");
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

/* ASM_DECLARE_FUNCTION_NAME.  With -mmangle-regparm, a public function
   without arguments that would take them in registers keeps its name, so
   that calls to it from any code agree, and is also labelled @name, which
   SAS/C calls a __regargs function without arguments.  A function without
   arguments is called the same way either way.  */

void
amigaos_declare_function_name (FILE *file, const char *name, tree decl)
{
  if (flag_mangle_regparm && TREE_PUBLIC (decl) && name[0] != '*'
      && !strchr (name, '@'))
    {
      tree fntype = TREE_TYPE (decl);
      tree args = TYPE_ARG_TYPES (fntype);

      if (args && TREE_VALUE (args) == void_type_node
	  && m68k_fntype_regparm_p (fntype))
	{
	  const char *at = ACONCAT (("@", name, NULL));

	  targetm.asm_out.globalize_label (file, at);
	  ASM_OUTPUT_LABEL (file, at);
	}
    }
  ASM_OUTPUT_FUNCTION_LABEL (file, name, decl);
}

void
amigaos_insert_attribute (tree decl, tree * attr)
{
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

  /* May be called with a type node, e.g. for attributes after the
     closing brace of a struct definition (finish_struct applies them
     to the record type).  amigaos_handle_type_attribute warns about
     chip, far and fast there.  */
  if (!DECL_P (decl))
    return;

  tree t1;
  for (t1 = *attr;t1; t1 = TREE_CHAIN (t1))
    {
  tree name = TREE_PURPOSE(t1);
  if (name->base.code != IDENTIFIER_NODE)
	  continue;

  if (is_attribute_p("chip", name) || is_attribute_p("far", name) || is_attribute_p("fast", name))
    {
      /* amigaos_handle_type_attribute warns about a function.  */
      if (TREE_CODE (decl) == FUNCTION_DECL)
	continue;

      if (TREE_CODE (decl) != VAR_DECL)
	{
	  error ("%qs attribute can only be specified for variables", IDENTIFIER_POINTER(name));
	  return;
	}

      if (! TREE_STATIC (decl) && ! DECL_EXTERNAL (decl))
	{
	  error ("%qs attribute cannot be specified for local variables", IDENTIFIER_POINTER(name));
	  return;
	}

      char const * section_name;
      if (is_attribute_p("chip", name))
	section_name = AMIGA_CHIP_SECTION_NAME;
      else if (is_attribute_p("fast", name))
	section_name = AMIGA_FAST_SECTION_NAME;
      else
	section_name = AMIGA_FAR_SECTION_NAME;

      /* The decl may have already been given a section attribute from
	     a previous declaration.  Ensure they match.  */
      if (DECL_SECTION_NAME (decl) == NULL)
	set_decl_section_name(decl, section_name);
      else if (strcmp (DECL_SECTION_NAME (decl), section_name) )
	{
	  error_at (DECL_SOURCE_LOCATION(decl),
		  "%qs attribute conflicts with previous declaration", IDENTIFIER_POINTER(name));
	}
    }
  else
    {
//      warning (OPT_Wattributes, "%'%s%' attribute unknown", IDENTIFIER_POINTER(name));
    }
    }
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
