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
#define INCLUDE_STRING
#include "system.h"
#include "coretypes.h"
#include "backend.h"
#include "cfghooks.h"
#include "tree.h"
#include "stringpool.h"
#include "attribs.h"
#include "rtl.h"
#include "df.h"
#include "cgraph.h"
#include "alias.h"
#include "fold-const.h"
#include "gimple.h"
#include "calls.h"
#include "stor-layout.h"
#include "varasm.h"
#include "regs.h"
#include "insn-config.h"
#include "conditions.h"
#include "output.h"
#include "insn-attr.h"
#include "recog.h"
#include "diagnostic-core.h"
#include "flags.h"
#include "expmed.h"
#include "dojump.h"
#include "explow.h"
#include "memmodel.h"
#include "emit-rtl.h"
#include "stmt.h"
#include "expr.h"
#include "reload.h"
#include "tm_p.h"
#include "target.h"
#include "debug.h"
#include "cfgrtl.h"
#include "cfganal.h"
#include "lcm.h"
#include "cfgbuild.h"
#include "cfgcleanup.h"
#include "insn-codes.h"
#include "opts.h"
#include "optabs.h"
#include "builtins.h"
#include "rtl-iter.h"
#include "toplev.h"
#include "df.h"

//#define MYDEBUG 1
#ifdef MYDEBUG
#define DPRINTF(x) fprintf x;
#else
#define DPRINTF(x)
#endif

/*
 * begin-GG-local: explicit register specification for parameters.
 *
 * Reworked and ported to gcc-6.2.0 by Stefan "Bebbo" Franke.
 */

extern rtx
m68k_static_chain_rtx(const_tree fntype,
			       bool incoming ATTRIBUTE_UNUSED);

/**
 * Define this here and add it to tm_p -> all know the custom type and allocate/use the correct size.
 */
struct m68k_args
{
  int num_of_regs;
  long regs_already_used;
  int last_arg_reg;
  int last_arg_len;
  int arg_num; /* Needed to lookup the original function type. */
  tree current_param_type; /* New field: formal type of the current argument.  */
  tree current_parm_decl;  /* Callee PARM_DECL cursor: its type keeps the asmreg
			      attribute that composite_type strips from fntype's
			      arg types on a prototype/definition spelling
			      mismatch.  */
  tree fntype; /* initial function type */
  bool local; /* registers by m68k_local_regparm_p */
  const_tree local_param; /* If LOCAL, the current argument in the argument
			     types of the function itself.  */
  bool incoming; /* the current function's own parameters, not a call */
  bool sas; /* assign registers as -msasregparm does */
  bool no_fp_regs; /* FP arguments go on the stack */
  const char *helper_regs; /* for a libcall with arguments in registers, the
			      first register of each, such as "d0d2"; or null */
  /* For each hard register an argument starts in: the index of that
     argument and the mode m68k_function_arg gave it, or -1.  */
  int reg_arg[FIRST_PSEUDO_REGISTER];
  machine_mode reg_arg_mode[FIRST_PSEUDO_REGISTER];
};

static struct m68k_args mycum, othercum;

bool m68k_is_ok_for_sibcall(tree decl, tree exp);

/* Whether each register outside ALLOWED that an argument of call EXP,
   set up in CUM, takes holds the incoming value of a parameter of the
   current function in that same call-saved register and mode.  The
   sibcall epilogue restores such a register to its incoming value before
   the jump, or leaves it alone when the prologue did not save it, and
   either way it holds the argument.  The registers are those
   regs_already_used marks and every register a recorded argument spans.
   An argument of more than one register that reaches outside ALLOWED,
   such as a _Complex int in d1 and d2, is refused, even when
   regs_already_used marks only its first register.  */

static bool
m68k_sibcall_args_are_incoming (const struct m68k_args *cum, tree exp,
				long allowed)
{
  long regs = cum->regs_already_used;
  for (int regno = 0; regno < FIRST_PSEUDO_REGISTER; regno++)
    if (cum->reg_arg[regno] >= 0)
      {
	int end = regno + hard_regno_nregs (regno, cum->reg_arg_mode[regno]);
	if (end > FIRST_PSEUDO_REGISTER)
	  return false;
	long span = 0;
	for (int r = regno; r < end; r++)
	  span |= 1L << r;
	if (end > regno + 1 && (span & ~allowed))
	  return false;
	regs |= span;
      }
  regs &= ~allowed;
  if (regs == 0)
    return true;

  if (cum->arg_num != call_expr_nargs (exp))
    return false;

  for (int regno = 0; regno < FIRST_PSEUDO_REGISTER; regno++)
    {
      if (!(regs & (1L << regno)))
	continue;

      int i = cum->reg_arg[regno];
      machine_mode mode = cum->reg_arg_mode[regno];
      if (i < 0
	  || !INT_REGNO_P (regno)
	  || regno == FRAME_POINTER_REGNUM
	  || call_used_or_fixed_reg_p (regno)
	  || GET_MODE_SIZE (mode) > UNITS_PER_WORD)
	return false;

      tree arg = CALL_EXPR_ARG (exp, i);
      if (!(INTEGRAL_TYPE_P (TREE_TYPE (arg))
	    || POINTER_TYPE_P (TREE_TYPE (arg)))
	  || TREE_CODE (arg) != SSA_NAME
	  || !SSA_NAME_IS_DEFAULT_DEF (arg)
	  || !SSA_NAME_VAR (arg)
	  || TREE_CODE (SSA_NAME_VAR (arg)) != PARM_DECL
	  || DECL_CONTEXT (SSA_NAME_VAR (arg)) != current_function_decl)
	return false;

      rtx incoming = DECL_INCOMING_RTL (SSA_NAME_VAR (arg));
      if (!incoming || !REG_P (incoming)
	  || REGNO (incoming) != (unsigned) regno
	  || GET_MODE (incoming) != mode)
	return false;
    }
  return true;
}

/**
 * Sibcall is only ok, if max regs d0/d1/a0/a1 (and fp0) are used; they are
 * call clobbered and the sibcall epilogue leaves them alone, while any other
 * register may be restored from the stack before the jump.  An argument in
 * any other register is ok when it is the incoming value of the same
 * register (m68k_sibcall_args_are_incoming).
 * A target that is not a direct call m68k_symbolic_jump can branch to (an
 * indirect call, or a direct one with -m68000 -mpcrel) is loaded into an
 * address register of its own by
 * m68k_legitimize_sibcall_address: STATIC_CHAIN_REGNUM (a0 on AmigaOS)
 * unless an argument lives there, then the other scratch address register.
 * With arguments in both a0 and a1 there is no register left for the
 * target and the call stays a normal call.
 */
bool m68k_is_ok_for_sibcall(tree decl, tree exp)
{
  /* othercum describes the call expand_call just set up with the function
     type of the call expression.  Compare with that type, not with the
     decl's: after a prototype/definition spelling mismatch the decl's
     composited type is a different node and the sibcall was refused.  */
  tree fntype = TREE_TYPE (TREE_TYPE (CALL_EXPR_FN (exp)));
  /* A call to the current function is set up in mycum, not othercum
     (see m68k_init_cumulative_args), so a self tail call was always
     refused and [[gnu::musttail]] on a recursive call errored out.  */
  struct m68k_args *cum = decl == current_function_decl ? &mycum : &othercum;
  if (cum->fntype == fntype)
    {
      long allowed = (1L << D0_REG) | (1L << (D0_REG + 1))
	| (1L << A0_REG) | (1L << A1_REG) | (1L << FP0_REG);
      m68k_sibcall_target_regno = STATIC_CHAIN_REGNUM;
      if (!decl || m68k_symbolic_jump == NULL)
	{
	  if (cum->regs_already_used & (1L << m68k_sibcall_target_regno))
	    m68k_sibcall_target_regno
	      = STATIC_CHAIN_REGNUM == A0_REG ? A1_REG : A0_REG;
	  allowed &= ~(1L << m68k_sibcall_target_regno);
	}
      return m68k_sibcall_args_are_incoming (cum, exp, allowed);
    }
  return false;
}

/* Argument-passing support functions.  */

/* Return N if ATTRS contains regparm (N), otherwise 0.  */

static int
m68k_regparm_attribute (tree attrs)
{
  tree attr = lookup_attribute ("regparm", attrs);
  return attr ? TREE_INT_CST_LOW (TREE_VALUE (TREE_VALUE (attr))) : 0;
}

/* Return true if FNTYPE has an explicit regparm (N) attribute or an
   explicit register for a parameter.  */

bool
m68k_explicit_regs_p (const_tree fntype)
{
  if (!fntype)
    return false;
  if (m68k_regparm_attribute (TYPE_ATTRIBUTES (fntype)) > 0)
    return true;
  for (const_tree arg = TYPE_ARG_TYPES (fntype); arg; arg = TREE_CHAIN (arg))
    if (lookup_attribute ("asmreg", TYPE_ATTRIBUTES (TREE_VALUE (arg))))
      return true;
  return false;
}

/* Set CUM up for the arguments of a call through FNTYPE, null for a
   libcall: how many registers they may take, and the structure-return
   register as already used.  */

static void
m68k_init_arg_regs (struct m68k_args *cum, const_tree fntype)
{
  int regparm = sas_regparm ? 2 : m68k_regparm;

  cum->num_of_regs = 0;
  cum->last_arg_reg = -1;
  cum->regs_already_used = 0;
  cum->arg_num = 0;
  cum->sas = false;
  cum->no_fp_regs = false;
  cum->local = false;
  cum->local_param = NULL_TREE;
  cum->helper_regs = nullptr;
  for (int i = 0; i < FIRST_PSEUDO_REGISTER; i++)
    cum->reg_arg[i] = -1;

  if (!fntype)
    return;

  cum->num_of_regs = regparm > 0 ? regparm : 0;
  tree attrs = TYPE_ATTRIBUTES (fntype);
  if (attrs)
    {
      int no = m68k_regparm_attribute (attrs);

      /* Only built-in functions have "fn spec"; see
	 m68k_init_cumulative_args.  */
      if (lookup_attribute ("stkparm", attrs)
	  || (no <= 0 && lookup_attribute ("fn spec", attrs)))
	cum->num_of_regs = 0;
      else
	{
	  /* On AmigaOS, only regparm (N) with N > 0 overrides the count
	     set above.  regparm (0) and unrelated attributes keep it,
	     so with -mregparm=0 they use the stack like a plain prototype.
	     Other targets retain their existing attributed-type ABI.  */
#ifndef TARGET_AMIGAOS
	  cum->num_of_regs = regparm != 0 ? regparm : M68K_DEFAULT_REGPARM;
#endif
	  if (no > 0)
	    cum->num_of_regs = no < M68K_MAX_REGPARM ? no : M68K_MAX_REGPARM;
	}
    }

#ifdef TARGET_AMIGAOS
  /* The name of a function without a prototype can't say where its arguments
     are.  It is the one for stack callers.  */
  if (flag_mangle_regparm && !prototype_p (fntype))
    cum->num_of_regs = 0;
#endif

  /* If this is a vararg call, put all arguments on stack.  */
  if (TYPE_NO_NAMED_ARGS_STDARG_P (fntype))
    cum->num_of_regs = 0;
  if (cum->num_of_regs)
    for (const_tree param = TYPE_ARG_TYPES (fntype); param;
	 param = TREE_CHAIN (param))
      if (!TREE_CHAIN (param) && TREE_VALUE (param) != void_type_node)
	cum->num_of_regs = 0;

#if ! defined (PCC_STATIC_STRUCT_RETURN) && defined (M68K_STRUCT_VALUE_REGNUM)
  /* If return value is a structure, and we pass the buffer address in a
   register, we cannot use this register for our own purposes.
   FIXME: Something similar would be useful for static chain.  */
  if (aggregate_value_p (TREE_TYPE (fntype), fntype))
    cum->regs_already_used |= (1 << M68K_STRUCT_VALUE_REGNUM);
#endif
}

/* The attribute that m68k_keep_stack_args gives a function.  The space keeps
   it apart from those that a program can use.  */
#define STACK_ARGS_ATTR "m68k stack args"

/* What m68k_no_arg_regs_p says for the command line alone.  */
static bool m68k_no_arg_regs_option;

/* Return true if one of the registers that m68k_local_regparm_p would use for
   arguments isn't free for that: -ffixed-REG or a global register variable
   takes it, or -fcall-saved-REG makes a function restore it, which would
   overwrite the argument of a sibcall.  */

static bool
m68k_no_arg_regs_p (void)
{
  for (int regno : { D0_REG, D0_REG + 1, A0_REG, A1_REG })
    if (fixed_regs[regno] || !call_used_regs[regno])
      return true;
  return false;
}

/* Remember what the options say about the registers, before there are any
   global register variables.  */

void
m68k_note_reg_options (void)
{
  m68k_no_arg_regs_option = m68k_no_arg_regs_p ();
}

/* Keep the arguments of DECL on the stack, even if it is a local function.  */

void
m68k_keep_stack_args (tree decl)
{
  if (!lookup_attribute (STACK_ARGS_ATTR, DECL_ATTRIBUTES (decl)))
    DECL_ATTRIBUTES (decl) = tree_cons (get_identifier (STACK_ARGS_ATTR),
					NULL_TREE, DECL_ATTRIBUTES (decl));
}

/* Remember on DECL, where it is defined, whether its arguments have to stay on
   the stack because of the registers.  During link-time optimization
   FIXED_REGS can't tell: a partition only has the global register variables
   that its own functions use, and only once it has compiled the first of
   them, so that a caller and the function could get different answers.  */

void
m68k_note_stack_args (tree decl)
{
  if (!in_lto_p && m68k_no_arg_regs_p ())
    m68k_keep_stack_args (decl);
}

/* Return true if DECL is a function that only this translation unit calls,
   and only directly, so that it can take its arguments in registers without
   an attribute or option for that.  The caller and the function must get the
   same answer, so look at the options of the function only.  */

static bool
m68k_local_regparm_p (tree decl)
{
  if (!decl || TREE_CODE (decl) != FUNCTION_DECL)
    return false;
  cgraph_node *node = cgraph_node::get (decl);
  if (!node)
    return false;
  node = node->function_symbol ();
  if (!node->local
      || !node->can_change_signature
      || !opt_for_fn (node->decl, optimize)
      || !opt_for_fn (node->decl, m68k_local_regparm)
      || profile_flag)
    return false;

  /* The prologue can need d0 for the stack limit then.  */
  if (M68K_OFFSETS_MUST_BE_WITHIN_SECTIONS_P && opt_fstack_limit_symbol_arg)
    return false;

  /* A sibcall needs a0 or a1 for the address of the function then, and with
     arguments in both of them, a musttail call would be an error.  */
  if (m68k_symbolic_jump == NULL)
    return false;

  /* All global register variables are known before the first function is
     compiled, except during link-time optimization, where the functions have
     the attribute.  */
  if (m68k_no_arg_regs_option
      || (!in_lto_p && m68k_no_arg_regs_p ())
      || lookup_attribute (STACK_ARGS_ATTR, DECL_ATTRIBUTES (node->decl)))
    return false;

  /* An explicit regparm (0) keeps the arguments on the stack, too.  */
  tree fntype = TREE_TYPE (node->decl);
  return (prototype_p (fntype)
	  && !stdarg_p (fntype)
	  && !DECL_STATIC_CHAIN (node->decl)
	  && !m68k_explicit_regs_p (fntype)
	  && !lookup_attribute ("regparm", TYPE_ATTRIBUTES (fntype))
	  && !lookup_attribute ("stkparm", TYPE_ATTRIBUTES (fntype)));
}

/* The type that is passed for an argument of type TYPE, as in assign_parms:
   a pointer for a C++ class that is passed by reference, and the first
   field of a transparent union.  */

static const_tree
m68k_passed_type (const_tree type)
{
  if (TREE_ADDRESSABLE (type))
    return build_pointer_type (const_cast<tree> (type));
  if (RECORD_OR_UNION_TYPE_P (type) && TYPE_TRANSPARENT_AGGR (type))
    return TREE_TYPE (first_field (type));
  return type;
}

/* Initialize a variable CUM of type CUMULATIVE_ARGS
 for a call to a function whose data type is FNTYPE.
 For a library call, FNTYPE is 0.  */

void
m68k_init_cumulative_args (CUMULATIVE_ARGS *cump, tree fntype, tree decl,
			   bool incoming)
{
  struct m68k_args * cum = decl == current_function_decl ? &mycum : &othercum;
  *cump = decl == current_function_decl;
  if (sas_regparm)
    m68k_regparm = 2;
  /* A call made before the function's prototype was seen has the old type.  */
  if (decl && (!fntype || !prototype_p (fntype)))
    fntype = TREE_TYPE(decl);

  /* -mregparm doesn't apply to built-in functions: the C libraries expect
     their arguments on the stack.  */
  if (decl && fndecl_built_in_p (decl) && !m68k_explicit_regs_p (fntype))
    fntype = NULL;

  /* The type of the call can have other attributes and other types for the
     arguments than that of the function, for example if one of them has a
     transparent union, or after a cast.  So can the PARM_DECLs.  Both sides
     must get the same registers, so take them from the type of the function
     only; see m68k_local_function_arg.  */
  tree local_type = NULL_TREE;
  if (fntype && m68k_local_regparm_p (decl))
    local_type = TREE_TYPE (cgraph_node::get (decl)->function_symbol ()->decl);
  m68k_init_arg_regs (cum, local_type ? local_type : fntype);
  if (local_type && cum->num_of_regs == 0)
    {
      cum->local = true;
      cum->local_param = TYPE_ARG_TYPES (local_type);
      cum->num_of_regs = 2;
      /* Only fp0 and fp1 are free in a function.  With arguments in them it
	 soon has to save another one, which takes 12 bytes on the stack.  */
      cum->no_fp_regs = true;
    }
  DPRINTF((stderr, "m68k_init_cumulative_args %s %d -> %d\r\n", decl ? lang_hooks.decl_printable_name (decl, 2) : "?", *cump, cum->num_of_regs));

  if (fntype)
    cum->current_param_type = TYPE_ARG_TYPES(cum->fntype = fntype);
  else
    /* Call to compiler-support function. */
    cum->current_param_type = cum->fntype = 0;

  /* When compiling the callee, the register-parameter bindings survive on the
     PARM_DECL types even when composite_type stripped them from fntype's arg
     types (prototype/definition spelling mismatch).  Walk the PARM_DECLs in
     parallel and prefer them for the asmreg lookup.  */
  cum->current_parm_decl = (decl && decl == current_function_decl
			    && TREE_CODE (decl) == FUNCTION_DECL)
			   ? DECL_ARGUMENTS (decl) : 0;
  cum->incoming = incoming;
  DPRINTF((stderr, "9m68k_init_cumulative_args %p -> %d\r\n", cum, cum->num_of_regs));
}

/* Initialize *CUMP for a call that the compiler makes to the library
   function LIBNAME.  If the name has a -mmangle-regparm prefix, that says
   which registers its arguments are in: d0 and d1 for @name, and the first
   register of each for _d0d2@name or _d0@name, whatever the options.  Other
   library functions take their arguments on the stack.  */

void
m68k_init_cumulative_libcall_args (CUMULATIVE_ARGS *cump, const_rtx libname)
{
  m68k_init_cumulative_args (cump, NULL_TREE, NULL_TREE, false);
  if (GET_CODE (libname) != SYMBOL_REF)
    return;

  struct m68k_args *cum = *cump ? &mycum : &othercum;
  const char *name = XSTR (libname, 0);
  const char *at = strchr (name, '@');
  if (at == name)
    cum->helper_regs = "d0d1";
  else if (at)
    {
      gcc_assert (name[0] == '_' && (at - name) % 2 == 1);
      cum->helper_regs = name + 1;
    }
}

int
m68k_function_arg_reg (unsigned regno)
{
  return (mycum.regs_already_used & (1 << regno)) != 0;
}

rtx
m68k_function_value(const_tree type, const_tree fn_decl_or_type, bool outgoing)
{
  machine_mode mode = TYPE_MODE(type);
  if (!fn_decl_or_type)
    fn_decl_or_type = outgoing ? mycum.fntype : othercum.fntype;
  if (fn_decl_or_type && TARGET_68881 && (mode == DFmode || mode == SFmode))
    return gen_rtx_REG (mode, FP0_REG);
  return gen_rtx_REG (mode, D0_REG);
}

bool
m68k_function_value_regno_p(unsigned regno) {
  if (TARGET_68881 && mycum.fntype)
	return regno == FP0_REG;
  return regno == D0_REG;
}


/* Update the data in CUM to advance over an argument.  */

void m68k_function_arg_advance (cumulative_args_t cum_v,
				       const function_arg_info & )
{
  struct m68k_args *cum = *get_cumulative_args (cum_v) ? &mycum : &othercum;
  /* Update the data in CUM to advance over an argument.  */

  DPRINTF((stderr, "m68k_function_arg_advance1 %p\r\n", cum));

  ++cum->arg_num;

  if (cum->last_arg_reg != -1)
    {
      int count;
      for (count = 0; count < cum->last_arg_len; count++)
	cum->regs_already_used |= (1 << (cum->last_arg_reg + count));
      cum->last_arg_reg = -1;
    }

  if (cum->local_param)
    cum->local_param = TREE_CHAIN (cum->local_param);
  if (cum->current_param_type)
    cum->current_param_type = TREE_CHAIN(cum->current_param_type);
  if (cum->current_parm_decl)
    cum->current_parm_decl = DECL_CHAIN(cum->current_parm_decl);
}

/* Define where to put the arguments to a function.
 Value is zero to push the argument on the stack,
 or a hard register in which to store the argument.

 MODE is the argument's machine mode.
 TYPE is the data type of the argument (as a tree).
 This is null for libcalls where that information may
 not be available.
 CUM is a variable of type CUMULATIVE_ARGS which gives info about
 the preceding args and about the function being called.  */

/* The register _m68k_function_arg picks for an argument of MODE and TYPE,
   or -1 for the stack.  Writes only CUM's last_arg_reg and last_arg_len, so
   it can run on a local m68k_args as well (m68k_place_next_arg).  */

static int
m68k_arg_regno (struct m68k_args * cum, machine_mode mode, const_tree type)
{
  if (cum->helper_regs)
    {
      /* The marker after the last argument.  */
      if (mode == VOIDmode)
	return -1;
      const char *reg = cum->helper_regs + 2 * cum->arg_num;
      /* The name has the register of every argument.  */
      gcc_assert (reg[0] == 'a' || reg[0] == 'd');
      cum->last_arg_reg = (reg[0] == 'a' ? A0_REG : D0_REG) + reg[1] - '0';
      cum->last_arg_len = hard_regno_nregs (cum->last_arg_reg, mode);
      return cum->last_arg_reg;
    }

  if (cum->num_of_regs)
    {
      int regbegin = -1, altregbegin = -1, len;

      /* FIXME: The last condition below is a workaround for a bug.  */
      if (TARGET_68881 && !cum->no_fp_regs && FLOAT_MODE_P(mode) &&
      GET_MODE_UNIT_SIZE (mode) <= 12 && (GET_MODE_CLASS (mode) != MODE_COMPLEX_FLOAT || mode == SCmode))
	{
	  regbegin = 16; /* FPx */
	  len = GET_MODE_NUNITS(mode);
	}
      /* FIXME: Two last conditions below are workarounds for bugs.  */
      else if (INTEGRAL_MODE_P (mode) && mode != CQImode && mode != CHImode)
	{
	  if (!type || POINTER_TYPE_P(type))
	    regbegin = 8; /* Ax */
	  else
	    regbegin = 0; /* Dx */

	  if (!sas_regparm && !cum->sas)
	    altregbegin = 8 - regbegin;
	  len = (GET_MODE_SIZE (mode) + (UNITS_PER_WORD - 1)) / UNITS_PER_WORD;
	}

      if (regbegin != -1)
	{
	  int reg;
	  long mask;

	  look_for_reg: mask = 1 << regbegin;
	  for (reg = 0; reg < cum->num_of_regs; reg++, mask <<= 1)
	    if (!(cum->regs_already_used & mask))
	      {
		int end;
		for (end = reg; end < cum->num_of_regs && end < reg + len; end++, mask <<= 1)
		  if (cum->regs_already_used & mask)
		    break;
		if (end == reg + len)
		  {
		    cum->last_arg_reg = reg + regbegin;
		    cum->last_arg_len = len;
		    break;
		  }
	      }

	  if (reg == cum->num_of_regs && altregbegin != -1)
	    {
	      DPRINTF((stderr, "look for alt reg\n"));
	      regbegin = altregbegin;
	      altregbegin = -1;
	      goto look_for_reg;
	    }
	}

      if (cum->last_arg_reg != -1)
	return cum->last_arg_reg;
    }
  return -1;
}

static struct rtx_def *
_m68k_function_arg (struct m68k_args * cum, machine_mode mode, const_tree type)
{
  DPRINTF((stderr, "m68k_function_arg numOfRegs=%d\r\n", cum ? cum->num_of_regs : 0));

  int regno = m68k_arg_regno (cum, mode, type);
  if (regno != -1)
    {
      DPRINTF((stderr, "-> gen_rtx_REG %d\r\n", regno));
      return gen_rtx_REG (mode, regno);
    }
  return 0;
}

/* Note in CUM that the current argument goes in REG, for
   m68k_sibcall_args_are_incoming, and return REG.  */

static rtx
m68k_note_arg_reg (struct m68k_args *cum, rtx reg)
{
  if (reg && REG_P (reg) && REGNO (reg) < FIRST_PSEUDO_REGISTER)
    {
      cum->reg_arg[REGNO (reg)] = cum->arg_num;
      cum->reg_arg_mode[REGNO (reg)] = GET_MODE (reg);
    }
  return reg;
}

/* Return where the argument AI goes in the call or function CUM describes, for
   a function that m68k_local_regparm_p accepts.  The type of the function says
   which register that is; AI only has the mode in it.  */

static rtx
m68k_local_function_arg (struct m68k_args *cum, const function_arg_info &ai)
{
  if (ai.end_marker_p ()
      || !cum->local_param
      || VOID_TYPE_P (TREE_VALUE (cum->local_param)))
    return NULL_RTX;

  const_tree type = m68k_passed_type (TREE_VALUE (cum->local_param));
  int regno = m68k_arg_regno (cum, TYPE_MODE (type), type);
  if (regno == -1)
    return NULL_RTX;
  if (ai.mode != BLKmode)
    return gen_rtx_REG (ai.mode, regno);

  /* A structure without a mode of its own, for a union with one.  A type of
     another size is an error in the program.  */
  int size = GET_MODE_SIZE (TYPE_MODE (type));
  if (int_size_in_bytes (ai.type) != size)
    return NULL_RTX;
  machine_mode mode = size < UNITS_PER_WORD ? TYPE_MODE (type) : word_mode;
  rtvec words = rtvec_alloc (cum->last_arg_len);
  for (int i = 0; i < cum->last_arg_len; i++)
    RTVEC_ELT (words, i)
      = gen_rtx_EXPR_LIST (VOIDmode, gen_rtx_REG (mode, regno + i),
			   GEN_INT (i * UNITS_PER_WORD));
  return gen_rtx_PARALLEL (BLKmode, words);
}

/* A C expression that controls whether a function argument is passed
 in a register, and which register. */

rtx m68k_function_arg (cumulative_args_t cum_v, const function_arg_info & ai)
{
  DPRINTF((stderr, "m68k_function_arg %p\r\n", cum_v.p));

  struct m68k_args *cum = *get_cumulative_args (cum_v) ? &mycum : &othercum;

  if (cum->local)
    return m68k_note_arg_reg (cum, m68k_local_function_arg (cum, ai));

  tree ptype = cum->current_parm_decl ? TREE_TYPE (cum->current_parm_decl)
	       : (cum->current_param_type ? TREE_VALUE (cum->current_param_type)
					  : NULL_TREE);
  tree asmtree = ai.type && ptype ? lookup_attribute("asmreg", TYPE_ATTRIBUTES(ptype)) : NULL_TREE;

  if (asmtree)
    {
      int i;
      tree fntype = cum->fntype;
      tree arg_types = TYPE_ARG_TYPES(fntype);
      tree this_arg_type = NULL;
      machine_mode unpromoted_mode;
      int arg_index = 0;

      cum->last_arg_reg = TREE_INT_CST_LOW(TREE_VALUE(TREE_VALUE(asmtree)));

      /* Find the correct argument type from fntype by position for data regs */
      /* cum->arg_num tells us which argument we're processing */
      if (cum->last_arg_reg < 8)
	for (this_arg_type = arg_types; this_arg_type; this_arg_type = TREE_CHAIN(this_arg_type))
	{
	  if (arg_index == cum->arg_num) /* You need to track arg_num in cum */
	  {
	    tree arg_type = TREE_VALUE(this_arg_type);
	    unpromoted_mode = TYPE_MODE(arg_type);
	    break;
	  }
	  arg_index++;
	}

      /* Fallback: use type */
      if (!this_arg_type)
        unpromoted_mode = TYPE_MODE(ai.type);

      /* A data or address register holds 4 bytes, an FP register a float
	 of any mode.  */
      cum->last_arg_len = hard_regno_nregs (cum->last_arg_reg,
					    unpromoted_mode);

      int arg_nregs = hard_regno_nregs (cum->last_arg_reg, ai.mode);
      location_t loc = cum->current_parm_decl
		       ? DECL_SOURCE_LOCATION (cum->current_parm_decl)
		       : input_location;

      /* Without an FPU the FP registers are fixed and no move pattern
	 reaches them, so LRA would loop on the copy in or out.  BLKmode has
	 size 0, which hard_regno_mode_ok accepts in any register.  */
      if ((FP_REGNO_P (cum->last_arg_reg) && !TARGET_HARD_FLOAT)
	  || unpromoted_mode == BLKmode
	  || !targetm.hard_regno_mode_ok (cum->last_arg_reg, unpromoted_mode))
	{
	  error_at (loc, "register %qs cannot hold an argument of type %qT",
		    reg_names[cum->last_arg_reg],
		    TYPE_MAIN_VARIANT (ai.type));
	  return 0;
	}

      /* The frame pointer is eliminated later, so an explicit argument
	 binding to it would be rewritten to SP.  An incoming single-register
	 SP parameter is fine: newlib's crt0 reads its entry stack pointer
	 that way.  A caller must never load an argument into SP, and a
	 multi-register argument must not spill into it.  */
      int span = MAX (cum->last_arg_len, arg_nregs);
      for (i = 0; i < span; ++i)
	if (cum->last_arg_reg + i == FRAME_POINTER_REGNUM
	    || (cum->last_arg_reg + i == STACK_POINTER_REGNUM
		&& (!cum->incoming || span > 1)))
	  {
	    error_at (loc, "register %qs is reserved for the frame or stack pointer",
		      reg_names[cum->last_arg_reg + i]);
	    return 0;
	  }

      for (i = 0; i < cum->last_arg_len; i++)
	{
	  if (cum->regs_already_used & (1 << (cum->last_arg_reg + i)))
	    {
	      error ("two parameters allocated for one register");
	      break;
	    }
	  cum->regs_already_used |= (1 << (cum->last_arg_reg + i));
	}

      return m68k_note_arg_reg (cum, gen_rtx_REG (unpromoted_mode,
						  cum->last_arg_reg));
    }
  return m68k_note_arg_reg (cum, _m68k_function_arg (cum, ai.mode, ai.type));
}

/* The register a parameter of type TYPE is bound to with __asm, or -1,
   and in *NREGS the number of registers from it that the argument takes,
   as m68k_function_arg counts them.  */

static int
m68k_asmreg_param_regno (const_tree type, int *nregs)
{
  tree asmtree = lookup_attribute ("asmreg", TYPE_ATTRIBUTES (type));

  if (!asmtree)
    return -1;
  int regno = TREE_INT_CST_LOW (TREE_VALUE (TREE_VALUE (asmtree)));
  *nregs = hard_regno_nregs (regno, TYPE_MODE (type));
  return regno;
}

/* Where the next argument, of type TYPE, goes in the call CUM describes:
   its register, or -1 for the stack.  Advances CUM past it.  */

static int
m68k_place_next_arg (struct m68k_args *cum, const_tree type)
{
  int len = 0;
  int regno = m68k_asmreg_param_regno (type, &len);

  if (regno == -1)
    {
      type = m68k_passed_type (type);
      regno = m68k_arg_regno (cum, TYPE_MODE (type), type);
      len = cum->last_arg_len;
    }
  if (regno != -1)
    for (int i = 0; i < len; i++)
      cum->regs_already_used |= (1 << (regno + i));
  cum->last_arg_reg = -1;
  return regno;
}

/* Whether calls through FNTYPE1 with arguments ARGS1 and through FNTYPE2
   with ARGS2 pass each argument in the same place.  Per-declaration
   choices (builtins, memset) and the static chain are not seen here.  */

bool
m68k_fntypes_place_args_alike (const_tree fntype1, const_tree args1,
			       const_tree fntype2, const_tree args2)
{
  struct m68k_args cum1, cum2;

  m68k_init_arg_regs (&cum1, fntype1);
  m68k_init_arg_regs (&cum2, fntype2);
  for (; args1 && args2
	 && TREE_VALUE (args1) != void_type_node
	 && TREE_VALUE (args2) != void_type_node;
       args1 = TREE_CHAIN (args1), args2 = TREE_CHAIN (args2))
    if (m68k_place_next_arg (&cum1, TREE_VALUE (args1))
	!= m68k_place_next_arg (&cum2, TREE_VALUE (args2)))
      return false;
  return true;
}

/* The registers the arguments of a function of type FNTYPE take, in
   argument order: "d0", "a1", "fp0", or "s" for an argument on the stack
   before the last one in a register; NULL if none is in a register.  The
   string is xmalloc'ed.  Set *SAS when every argument is where a SAS/C
   __regargs function takes it: what -msasregparm assigns.  */

char *
m68k_fntype_arg_regs (const_tree fntype, bool *sas)
{
  static const char *const names[] = {
    "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7",
    "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7",
    "fp0", "fp1", "fp2", "fp3", "fp4", "fp5", "fp6", "fp7"
  };
  struct m68k_args cum, sascum;
  char *regs = xstrdup ("");
  size_t used = 0;

  m68k_init_arg_regs (&cum, fntype);
  m68k_init_arg_regs (&sascum, fntype);
  /* -msasregparm, but a variadic function keeps the stack.  */
  sascum.sas = true;
  if (!stdarg_p (fntype))
    sascum.num_of_regs = 2;

  *sas = true;
  for (const_tree arg = TYPE_ARG_TYPES (fntype);
       arg && TREE_VALUE (arg) != void_type_node; arg = TREE_CHAIN (arg))
    {
      const_tree type = TREE_VALUE (arg);
      int regno = m68k_place_next_arg (&cum, type);
      type = m68k_passed_type (type);
      int sasregno = m68k_arg_regno (&sascum, TYPE_MODE (type), type);

      if (sasregno != -1)
	for (int i = 0; i < sascum.last_arg_len; i++)
	  sascum.regs_already_used |= 1 << (sasregno + i);
      sascum.last_arg_reg = -1;
      if (regno != sasregno)
	*sas = false;

      const char *name = (regno >= 0 && regno < (int) ARRAY_SIZE (names)
			  ? names[regno] : "s");
      regs = reconcat (regs, regs, name, NULL);
      if (regno != -1)
	used = strlen (regs);
    }
  if (!used)
    {
      free (regs);
      return NULL;
    }
  /* Stack arguments after the last register one say nothing.  */
  regs[used] = '\0';
  return regs;
}

/* Whether a function of type FNTYPE takes its arguments in registers:
   prototyped, not variadic, and with register parameters in effect, as
   -mregparm, -msasregparm or a regparm attribute make them, whether or
   not it has any.  */

bool
m68k_fntype_regparm_p (const_tree fntype)
{
  struct m68k_args cum;

  if (!prototype_p (fntype) || stdarg_p (fntype))
    return false;
  m68k_init_arg_regs (&cum, fntype);
  return cum.num_of_regs > 0;
}

/* What the stack entry of a function does before it falls through to the
   function itself (-mregparm-stack-entry).  The caller has passed every
   argument on the stack, but for those whose declaration names a register,
   and removes them all.  */

struct m68k_stack_entry
{
  /* A register argument, or a part of one, to load from the stack.  */
  struct load
  {
    unsigned int regno;
    machine_mode mode;
    HOST_WIDE_INT offset;
  };

  /* In argument order.  */
  auto_vec<load> loads;

  /* The long words of the stack arguments to move down to where they are
     without the register arguments, from the first to the second offset,
     in ascending order.  A function owns its stack arguments, so it may
     overwrite them.  */
  auto_vec<std::pair<HOST_WIDE_INT, HOST_WIDE_INT>> moves;
};

/* Work out in ENTRY the stack entry of function DECL.  Return false if it
   can't have one, with a warning if WARN.  */

static bool
m68k_get_stack_entry (const_tree decl, struct m68k_stack_entry *entry,
		      bool warn)
{
  const_tree fntype = TREE_TYPE (decl);
  location_t loc = DECL_SOURCE_LOCATION (decl);
  struct m68k_args cum;
  /* The return address is at 0.  */
  HOST_WIDE_INT from = UNITS_PER_WORD, to = UNITS_PER_WORD;

  m68k_init_arg_regs (&cum, fntype);
  const_tree parm = DECL_ARGUMENTS (decl);
  for (const_tree arg = TYPE_ARG_TYPES (fntype);
       arg && TREE_VALUE (arg) != void_type_node;
       arg = TREE_CHAIN (arg), parm = parm ? DECL_CHAIN (parm) : NULL_TREE)
    {
      const_tree type = TREE_VALUE (arg);
      int len;

      /* Both kinds of callers pass it in the register its declaration
	 names, which only the PARM_DECL has if a prototype differs: see
	 m68k_init_cumulative_args.  */
      if (parm && m68k_asmreg_param_regno (TREE_TYPE (parm), &len) != -1)
	type = TREE_TYPE (parm);
      if (m68k_asmreg_param_regno (type, &len) != -1)
	{
	  m68k_place_next_arg (&cum, type);
	  continue;
	}

      type = m68k_passed_type (type);
      int regno = m68k_place_next_arg (&cum, type);
      HOST_WIDE_INT size = int_size_in_bytes (type);
      if (size < 0)
	{
	  if (warn)
	    warning_at (loc, 0, "no stack entry for %qD: it has an argument "
			"of variable size", decl);
	  return false;
	}
      size = ROUND_UP (size, PARM_BOUNDARY / BITS_PER_UNIT);

      if (regno == -1)
	{
	  if (from != to)
	    for (HOST_WIDE_INT i = 0; i < size; i += UNITS_PER_WORD)
	      entry->moves.safe_push (std::make_pair (from + i, to + i));
	  to += size;
	}
      else
	{
	  /* An argument narrower than its slot is at the end of it, so
	     loading the whole slot is right for all integers.  */
	  machine_mode mode = SImode;
	  if (FP_REGNO_P (regno))
	    mode = GET_MODE_INNER (TYPE_MODE (type));

	  for (int i = 0; i < cum.last_arg_len; i++)
	    {
	      /* Stack callers keep values there, and the entry has no place
		 to restore them.  */
	      if (!call_used_or_fixed_reg_p (regno + i))
		{
		  if (warn)
		    warning_at (loc, 0, "no stack entry for %qD: it has an "
				"argument in %qs, which a function has to "
				"preserve", decl, reg_names[regno + i]);
		  return false;
		}
	      HOST_WIDE_INT offset = from + i * GET_MODE_SIZE (mode);
	      entry->loads.safe_push ({ (unsigned int) regno + i, mode,
					offset });
	    }
	}
      from += size;
    }

  /* Its callers may keep values in the registers that the entry loads.  */
  if (!entry->loads.is_empty ()
      && lookup_attribute ("saveallregs", TYPE_ATTRIBUTES (fntype)))
    {
      if (warn)
	warning_at (loc, 0, "no stack entry for %qD, a %qs function", decl,
		    "saveallregs");
      return false;
    }
  if (!entry->loads.is_empty ()
      && (m68k_get_function_kind (const_cast<tree> (decl))
	  != m68k_fk_normal_function))
    {
      if (warn)
	warning_at (loc, 0, "no stack entry for %qD, an interrupt function",
		    decl);
      return false;
    }
  return true;
}

/* Whether function DECL, which takes arguments in registers, can have a
   stack entry.  If not and WARN, warn about it.  */

bool
m68k_stack_entry_p (const_tree decl, bool warn)
{
  struct m68k_stack_entry entry;
  return m68k_get_stack_entry (decl, &entry, warn);
}

/* Output the code of the stack entry of function DECL to FILE, right before
   the label of the function.  */

void
m68k_output_stack_entry (FILE *file, const_tree decl)
{
  struct m68k_stack_entry entry;
  bool possible = m68k_get_stack_entry (decl, &entry, false);
  gcc_assert (possible);

  /* One movem loads arguments that are next to each other on the stack, if
     their registers are in ascending order.  It is smaller than two moves,
     and not slower on the 68000, but slower on later CPUs.  */
  unsigned int min_movem = !TARGET_68020 || optimize_size ? 2 : 3;
  unsigned int n = entry.loads.length ();
  for (unsigned int i = 0, end; i < n; i = end)
    {
      const m68k_stack_entry::load &first = entry.loads[i];

      for (end = i + 1; end < n; end++)
	if (!INT_REGNO_P (first.regno)
	    || !INT_REGNO_P (entry.loads[end].regno)
	    || entry.loads[end].regno <= entry.loads[end - 1].regno
	    || (entry.loads[end].offset
		!= entry.loads[end - 1].offset + UNITS_PER_WORD))
	  break;

      if (end - i >= min_movem)
	{
	  fprintf (file, "\tmovem.l " HOST_WIDE_INT_PRINT_DEC "(%s),",
		   first.offset, reg_names[SP_REG]);
	  for (unsigned int j = i; j < end; j++)
	    fprintf (file, "%s%s", j == i ? "" : "/",
		     reg_names[entry.loads[j].regno]);
	  fputc ('\n', file);
	  continue;
	}

      end = i + 1;
      const char *insn = (first.mode == SFmode ? "fmove.s"
			  : first.mode == DFmode ? "fmove.d"
			  : first.mode == XFmode ? "fmove.x" : "move.l");
      fprintf (file, "\t%s " HOST_WIDE_INT_PRINT_DEC "(%s),%s\n", insn,
	       first.offset, reg_names[SP_REG], reg_names[first.regno]);
    }

  for (const auto &move : entry.moves)
    fprintf (file, "\tmove.l " HOST_WIDE_INT_PRINT_DEC "(%s),"
	     HOST_WIDE_INT_PRINT_DEC "(%s)\n", move.first, reg_names[SP_REG],
	     move.second, reg_names[SP_REG]);
}

void
m68k_emit_regparm_clobbers (void)
{
  for (int i = 0; i < FIRST_PSEUDO_REGISTER; ++i)
    if (mycum.regs_already_used & (1 << i))
      {
	rtx reg = gen_raw_REG (Pmode, i);
	emit_insn (gen_rtx_CLOBBER(Pmode, gen_rtx_SET(reg, gen_rtx_MEM(Pmode, reg))));
      }
}

/* Return zero if the attributes on TYPE1 and TYPE2 are incompatible,
 one if they are compatible, and two if they are nearly compatible
 (which causes a warning to be generated). */

/* Not registered as TARGET_COMP_TYPE_ATTRIBUTES, and not to be: it returns
   0, which C makes an incompatible-pointer-types error.  AmigaOS uses
   amigaos_callconv_comp_type_attributes.  */
int
m68k_comp_type_attributes (const_tree type1, const_tree type2)
{
  DPRINTF((stderr, "m68k_comp_type_attributes\n"));
  /* Functions or methods are incompatible if they specify mutually exclusive
   ways of passing arguments. */
  if (TREE_CODE(type1) == FUNCTION_TYPE || TREE_CODE(type1) == METHOD_TYPE)
    {
      tree attrs1 = TYPE_ATTRIBUTES(type1);

      tree asm1 = lookup_attribute("asmregs", attrs1);
      tree stack1 = lookup_attribute("stkparm", attrs1);
      tree reg1 = lookup_attribute("regparm", attrs1);

      tree attrs2 = TYPE_ATTRIBUTES(type2);

      tree asm2 = lookup_attribute("asmregs", attrs2);
      tree stack2 = lookup_attribute("stkparm", attrs2);
      tree reg2 = lookup_attribute("regparm", attrs2);

      if ((asm1 && !asm2) || (!asm1 && asm2))
	return 0;

      if (reg1)
	{
	  if (stack2)
	    return 0;

	  int no1 = TREE_INT_CST_LOW(TREE_VALUE(TREE_VALUE(reg1)));
	  int no2 = reg2 ? TREE_INT_CST_LOW(TREE_VALUE(TREE_VALUE(reg2))) : m68k_regparm;
	  if (no1 != no2)
	    return 0;
	}
      else if (reg2)
	{
	  if (stack1)
	    return 0;

	  int no2 = TREE_INT_CST_LOW(TREE_VALUE(TREE_VALUE(reg2)));
	  if (m68k_regparm != no2)
	    return 0;
	}

      if (stack1) {
	  if (stack2)
	    return 1;
	  return m68k_regparm  <= 0;
      }

      if (stack2)
	  return m68k_regparm  <= 0;

      if (asm1)
	return 0 == strcmp(IDENTIFIER_POINTER(TREE_VALUE(asm1)), IDENTIFIER_POINTER(TREE_VALUE(asm2)));

    }
  return 1;
}
/* end-GG-local */

/* Handle a regparm, stkparm, saveds attribute;
 arguments as in struct attribute_spec.handler.  */
tree
m68k_handle_type_attribute (tree *node, tree name, tree args, int flags ATTRIBUTE_UNUSED, bool *no_add_attrs)
{
  tree nnn = *node;
  do
    { // while (0);
      DPRINTF((stderr, "%p with treecode %d\n", node, TREE_CODE(nnn)));
      if (TREE_CODE (nnn) == FUNCTION_DECL || TREE_CODE (nnn) == FUNCTION_TYPE || TREE_CODE (nnn) == METHOD_TYPE)
	{
	  /* 'regparm' accepts one optional argument - number of registers in
	   single class that should be used to pass arguments.  */
	  if (is_attribute_p ("regparm", name))
	    {
	      DPRINTF((stderr, "regparm found\n"));

	      if (lookup_attribute ("stkparm", TYPE_ATTRIBUTES(nnn)))
		{
		  error ("%<regparm%> and %<stkparm%> aka %<__stdargs%> are mutually exclusive");
		  break;
		}
	      if (args && TREE_CODE (args) == TREE_LIST)
		{
		  tree val = TREE_VALUE(args);
		  DPRINTF((stderr, "regparm with val: %d\n", TREE_CODE(val)));
		  if (TREE_CODE (val) == INTEGER_CST)
		    {
		      unsigned no = TREE_INT_CST_LOW(val);
		      if (no > M68K_MAX_REGPARM)
			{
			  error ("%<regparm%> attribute: value %d not in [0 - %d]", no,
			  M68K_MAX_REGPARM);
			  break;
			}
		    }
		  else
		    {
		      error ("invalid argument(s) to %<regparm%> attribute");
		      break;
		    }
		}
	    }
	  else if (is_attribute_p ("stkparm", name))
	    {
	      if (lookup_attribute ("regparm", TYPE_ATTRIBUTES(nnn)))
		{
		  error ("%<regparm%> and %<stkparm%> aka %<__stdargs%> are mutually exclusive");
		  break;
		}
	    }
	  else
	    {
	      warning (OPT_Wattributes, "%qs attribute only applies to data", IDENTIFIER_POINTER(name));
	    }
	}
      else
	{
	  if (is_attribute_p ("asmreg", name))
	    {
	      if (args && TREE_CODE (args) == TREE_LIST)
		{
		  tree val = TREE_VALUE(args);
		  if (TREE_CODE (val) == INTEGER_CST)
		    {
		      unsigned no = TREE_INT_CST_LOW(val);
		      if (no >= 23)
			{
			  error ("%<asmreg%> attribute: value %d not in [0 - 23]", no);
			  break;
			}
		    }
		  else
		    {
		      error ("invalid argument(s) to %<asmreg%> attribute");
		      break;
		    }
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

/* TARGET_STATIC_CHAIN.  The static chain goes in the first of
   STATIC_CHAIN_REGNUM, a0, a1, d1, d0, a2, a3 and a6 that is not fixed and
   that no argument of the function takes, as its type places them: __asm
   bindings with every register they span, -mregparm registers and the struct
   value register.  A call through a trampoline places the arguments by the
   type alone, so the chain must not move them.

   a2, a3 and a6 are only for direct calls: see m68k_trampoline_init.  */

rtx
m68k_static_chain_rtx (const_tree fndecl_or_type,
		       bool incoming ATTRIBUTE_UNUSED)
{
  static const int candidates[] = {
    STATIC_CHAIN_REGNUM, A0_REG, A1_REG, D0_REG + 1, D0_REG,
    A0_REG + 2, A0_REG + 3, A0_REG + 6
  };
  const_tree fntype = DECL_P (fndecl_or_type) ? TREE_TYPE (fndecl_or_type)
					     : fndecl_or_type;
  struct m68k_args cum;

  m68k_init_arg_regs (&cum, fntype);
  for (const_tree arg = TYPE_ARG_TYPES (fntype);
       arg && TREE_VALUE (arg) != void_type_node; arg = TREE_CHAIN (arg))
    m68k_place_next_arg (&cum, TREE_VALUE (arg));

  for (unsigned i = 0; i < ARRAY_SIZE (candidates); i++)
    if (!(cum.regs_already_used & (1 << candidates[i]))
	&& !fixed_regs[candidates[i]])
      return gen_rtx_REG (Pmode, candidates[i]);

  error ("no register is free for the static chain");
  return gen_rtx_REG (Pmode, STATIC_CHAIN_REGNUM);
}

static unsigned HOST_WIDE_INT
get_env_uint (char const * name ATTRIBUTE_UNUSED, unsigned HOST_WIDE_INT dflt)
{
#if M68K_SWITCHES_MODE
  unsigned HOST_WIDE_INT r;
  const char *env = getenv (name);
  if (env && *env)
    r = strtoul (env, NULL, 10);
  else
    r = dflt;   /* default */
//fprintf(stderr, "%s = %d\n", name, r);
  return r;
#else
  return dflt;
#endif
}

/* Implement TARGET_USE_MOVE_BY_PIECES_INFRASTRUCTURE_P.
 */
bool
m68k_use_by_pieces_infrastructure_p (unsigned HOST_WIDE_INT size,
                                     unsigned int align ATTRIBUTE_UNUSED,
                                     enum by_pieces_operation op,
                                     bool speed_p)
{
  /* From the 68020 on, m68k_emit_movmemsi copies a byte aligned block
     with long moves through (An)+.  The pieces would be single bytes,
     each followed by an add to its pointer, and fwprop can fold the
     first add into the next address before auto_inc_dec pairs them.  */
  if (op == MOVE_BY_PIECES && speed_p && align < 16 && TARGET_68020)
    return false;

  /* ALIGN is in bits.  Word alignment is as good as long alignment for
     the pieces, and nothing beyond a long helps: a 16384-byte aligned
     struct must not turn a 48 KB memset into thousands of stores
     (c-c++-common/torture/builtin-clear-padding-2.c at -Os).  */
  if (align >= 16) align = 32;
  /* When optimizing for size, a block above 8 bytes goes to the block
     expanders, m68k_emit_movmemsi and m68k_emit_setmemsi, which emit up
     to 7 straight moves or a dbra loop.  The limit of 8 was chosen when
     such a block became a call, which came out smaller than the pieces
     on the projects measured; it has not been measured against the
     expanders' moves and loops.  */
  unsigned HOST_WIDE_INT max = get_env_uint ("M68K_BY_PIECES_MAX",
					     speed_p ? 48 : 8);
  return size * 32 <= max * align;
}

/* A dbra loop starts a new basic block, and LRA can only replace the frame
   pointer by the stack pointer if the stack is at its base level wherever a
   block with successors ends (see init_elimination).  Return true if it will
   be there once do_pending_stack_adjust has run.  That isn't so while the
   arguments of a call are being pushed.

   This must not emit the adjustment itself: the block expanders can still
   fail, and the insns they emitted are then thrown away.  */

static bool
m68k_stack_level_allows_loop_p (void)
{
  return (inhibit_defer_pop == 0
	  && known_eq (stack_pointer_delta, pending_stack_adjust));
}

/* Start a counted loop of the block expanders, whose body runs NLOOPS + 1
   times, and put LOOPLABEL at its head.  Return the counter, which
   m68k_block_loop_end takes.

   ColdFire has no dbra, and dbne_hi is not available there: it counts a
   long with dbne_si, which is subq.l and a branch on the borrow.  */

static rtx
m68k_block_loop_begin (HOST_WIDE_INT nloops, rtx looplabel)
{
  machine_mode mode = TARGET_COLDFIRE ? SImode : HImode;
  rtx counter = gen_reg_rtx (mode);

  /* The expanders open a loop only for a second iteration or more, and
     m68k_block_loop_max keeps a word counter within its range.  */
  gcc_assert (nloops > 0 && (mode == SImode || nloops <= 65535));

  emit_move_insn (counter, gen_int_mode (nloops, mode));
  do_pending_stack_adjust ();
  emit_label (looplabel);
  return counter;
}

/* Return the largest NLOOPS a block expander may pass to
   m68k_block_loop_begin: the environment variable NAME if it is set,
   DFLT otherwise.  A word counter runs at most 65536 iterations, so an
   override above 65535 must not wrap it; ColdFire's long counter is
   bounded by the int the expanders count in.  */

static HOST_WIDE_INT
m68k_block_loop_max (char const *name, unsigned HOST_WIDE_INT dflt)
{
  unsigned HOST_WIDE_INT max = get_env_uint (name, dflt);

  if (!TARGET_COLDFIRE && max > 65535)
    max = 65535;
  else if (max > INT_MAX)
    max = INT_MAX;
  return max;
}

/* Close the loop that m68k_block_loop_begin opened with COUNTER and
   LOOPLABEL.  */

static void
m68k_block_loop_end (rtx counter, rtx looplabel)
{
  if (GET_MODE (counter) == SImode)
    emit_jump_insn (gen_dbne_si (counter, looplabel));
  else
    emit_jump_insn (gen_dbne_hi (counter, looplabel));
}

int
m68k_emit_setmemsi(rtx blkdest, rtx val, rtx length, rtx alignment)
{
  int align = INTVAL(alignment);
  int size = INTVAL(length);
  const bool for_size = optimize_insn_for_size_p ();
  int n = for_size ? 1 : 16;
  rtx regdst = XEXP(blkdest, 0);
  rtx src, dst;
  int rest = 0;

  int value = INTVAL(val) & 0xff;
  /* Below the 68020 an odd word or long access faults, so byte-aligned
     blocks go byte by byte there.  This depends on the CPU selected, not
     on -mtune: -m68000 -mtune=68020-60 still runs on a 68000.  */
  const bool bytewise = align == 1 && !TARGET_68020;

  /* A register is the fastest source of a store even for zero, where it
     beats clr.  One store in a loop is shorter with the constant.  */
  if (!for_size)
    {
      HOST_WIDE_INT v = (signed char) value;
      if (!bytewise)
	{
	  v = (unsigned char) value;
	  v |= v << 8;
	  v |= v << 16;
	}
      src = gen_reg_rtx (SImode);
      emit_insn (gen_m68k_setmem_value (src, gen_int_mode (v, SImode)));
      if (bytewise)
	src = gen_lowpart (QImode, src);
    }
  else if (value != 0)
    {
      if (bytewise)
        {
	  src = gen_reg_rtx(QImode);
	  emit_move_insn (src, GEN_INT((signed char )value));
        }
      else
	{
	  src = gen_reg_rtx(SImode);
	  HOST_WIDE_INT v = (unsigned char)value;
	  v |= v << 8;
	  v |= v << 16;

	  emit_move_insn(src, gen_int_mode(v, SImode));
	}
    }
  else
    src = val;

  /* SBF: allocate tmp reg.
   * auto-inc-dec may benefit - maybe not.
   */
  dst = gen_reg_rtx(SImode);
  rtx_insn * dinsn = emit_move_insn(dst, regdst);
  add_reg_note (dinsn, REG_INC, dst);

  regdst = dst;

  /* move bytes. */
  if (bytewise)
    {
      dst = gen_rtx_MEM(QImode, gen_rtx_POST_INC(SImode, regdst));
    }
  else
    {
      rest = size % 4;
      size /= 4;
      dst = gen_rtx_MEM(SImode, gen_rtx_POST_INC(SImode, regdst));
    }

  /* When optimizing for size, up to 7 stores go straight, and more are
     one store in a dbra loop, which is shorter than the call to memset
     at any length.  */
  if (for_size && size > 0 && size <= 7)
    n = size;

  int nloops = size / n - 1;

  /* Above this size, the generic implementation using MOVEM is faster.
     nloops is -1 below one unrolled iteration; keep the comparison signed.
     When optimizing for size, the loop is shorter than the call at any
     length, but it stops at 1024 stores, 4 KB in longs and 1 KB in bytes:
     memset is faster on larger blocks, and from the 68020 on this applies
     to every memset with a constant size, such as clearing a screen.  */
  if (nloops > m68k_block_loop_max ("M68K_SETMEMSI_MAX_NLOOPS",
				    for_size ? 1023 : 63))
    return false;

  if (nloops > 0 && !m68k_stack_level_allows_loop_p ())
    return false;

  int single = size % n;

  if (nloops == 0)
    single += n;
  else if (nloops > 0)
    {
      rtx looplabel = gen_label_rtx ();
      rtx counter = m68k_block_loop_begin (nloops, looplabel);

      int count = n;
      while (count-- > 0)
        {
          rtx_insn *insn = emit_move_insn(dst, src);
          add_reg_note(insn, REG_INC, regdst);
        }

      m68k_block_loop_end (counter, looplabel);
    }

  while (single-- > 0)
    {
      rtx_insn *insn = emit_move_insn (dst, src);
      add_reg_note (insn, REG_INC, regdst);
    }

  // move trailing data
  if (rest & 2)
    {
      dst = gen_rtx_MEM (HImode, gen_rtx_POST_INC(SImode, regdst));
      rtx_insn *insn = emit_move_insn (dst,
				       GEN_INT(value + (signed char )value * 0x100));
      add_reg_note (insn, REG_INC, regdst);
    }
  if (rest & 1)
    {
      dst = gen_rtx_MEM (QImode, gen_rtx_POST_INC(SImode, regdst));
      rtx_insn *insn = emit_move_insn (dst, GEN_INT((signed char )value));
      add_reg_note (insn, REG_INC, regdst);
    }

  return true;
}

/* Output the insn m68k_block_copy_loop: the counter, then OPERANDS[5]
   moves of OPERANDS[6] bytes each from (OPERANDS[3])+ to (OPERANDS[2])+
   in a dbra loop that copies OPERANDS[4] bytes.  */
const char *
m68k_output_block_copy_loop (rtx *operands)
{
  int moves = INTVAL (operands[5]);
  machine_mode mode = INTVAL (operands[6]) == 1 ? QImode : SImode;
  rtx label = gen_label_rtx ();
  rtx xops[5];

  /* The operands as RTL, so that the output has the syntax of the
     assembler.  */
  xops[0] = gen_rtx_MEM (mode, gen_rtx_POST_INC (SImode, operands[2]));
  xops[1] = gen_rtx_MEM (mode, gen_rtx_POST_INC (SImode, operands[3]));
  xops[2] = operands[7];
  xops[3] = GEN_INT (INTVAL (operands[4])
		     / (moves * GET_MODE_SIZE (mode)) - 1);
  xops[4] = label;
  output_asm_insn (IN_RANGE (INTVAL (xops[3]), 0, 127)
		   ? "moveq %3,%2" : "move%.w %3,%2", xops);
  (*targetm.asm_out.internal_label) (asm_out_file, "L",
				     CODE_LABEL_NUMBER (label));
  while (moves-- > 0)
    output_asm_insn (mode == QImode ? "move%.b %1,%0" : "move%.l %1,%0",
		     xops);
  output_asm_insn ("dbra %2,%l4", xops);
  return "";
}

/* Output the insn m68k_strlen_end: a loop that leaves OPERANDS[0] after the
   terminator of the string it points to.  */
const char *
m68k_output_strlen_loop (rtx *operands)
{
  rtx xops[2];

  xops[0] = gen_rtx_MEM (QImode, gen_rtx_POST_INC (SImode, operands[0]));
  xops[1] = gen_label_rtx ();
  (*targetm.asm_out.internal_label) (asm_out_file, "L",
				     CODE_LABEL_NUMBER (xops[1]));
  output_asm_insn ("tst%.b %0\n\tjne %l1", xops);
  return "";
}

/* Output the insns m68k_strcmp and m68k_strncmp: compare the strings at S1
   and S2, and set RESULT to the difference of the first two characters that
   differ, or to 0.  CHAR2 holds the character of S2.  COUNT is NULL or the
   largest number of characters to compare, minus 1.  */
const char *
m68k_output_strcmp_loop (rtx result, rtx s1, rtx s2, rtx char2, rtx count)
{
  rtx xops[7];

  xops[0] = result;
  xops[1] = char2;
  xops[2] = gen_rtx_MEM (QImode, gen_rtx_POST_INC (SImode, s1));
  xops[3] = gen_rtx_MEM (QImode, gen_rtx_POST_INC (SImode, s2));
  xops[4] = gen_label_rtx ();
  xops[5] = gen_label_rtx ();
  xops[6] = count;
  output_asm_insn ("moveq #0,%0\n\tmoveq #0,%1", xops);
  (*targetm.asm_out.internal_label) (asm_out_file, "L",
				     CODE_LABEL_NUMBER (xops[4]));
  output_asm_insn ("move%.b %3,%1\n\tmove%.b %2,%0\n\tjeq %l5\n\t"
		   "cmp%.b %1,%0", xops);
  output_asm_insn (count ? "dbne %6,%l4" : "jeq %l4", xops);
  (*targetm.asm_out.internal_label) (asm_out_file, "L",
				     CODE_LABEL_NUMBER (xops[5]));
  output_asm_insn ("sub%.l %1,%0", xops);
  return "";
}

/* A MEM_REF for a string builtin often names a pointer SSA_NAME,
   even for a constant offset from another pointer.  Only look through
   an actual pointer addition.  A MEM with an unknown offset may have
   lost part of its address and is not sufficient evidence.  */

static tree
m68k_block_base (rtx mem, HOST_WIDE_INT *offset)
{
  tree ref = MEM_EXPR (mem);
  if (!ref || TREE_CODE (ref) != MEM_REF
      || !integer_zerop (TREE_OPERAND (ref, 1))
      || !MEM_OFFSET_KNOWN_P (mem) || !known_eq (MEM_OFFSET (mem), 0))
    return NULL_TREE;

  tree base = TREE_OPERAND (ref, 0);
  if (TREE_CODE (base) != SSA_NAME)
    return NULL_TREE;
  *offset = 0;
  gimple *def = SSA_NAME_DEF_STMT (base);
  if (def && is_gimple_assign (def)
      && gimple_assign_rhs_code (def) == POINTER_PLUS_EXPR
      && TREE_CODE (gimple_assign_rhs2 (def)) == INTEGER_CST)
    {
      *offset = wi::to_wide (gimple_assign_rhs2 (def)).to_shwi ();
      base = gimple_assign_rhs1 (def);
      if (TREE_CODE (base) != SSA_NAME)
	return NULL_TREE;
    }
  return base;
}

/* movmemsi (memmove) allows overlap.  Only stream the copy if
   its direction is known.  cpymemsi passes false.  */
int
m68k_emit_movmemsi(rtx blkdest, rtx blksrc, rtx length, rtx alignment,
		   bool may_overlap)
{
  int align = INTVAL(alignment);
  int size = INTVAL(length);
  const bool for_size = optimize_insn_for_size_p ();
  int n = for_size ? 1 : 16;

  rtx regsrc = XEXP(blksrc, 0);
  rtx regdst = XEXP(blkdest, 0);
  rtx src, dst;
  int rest = 0;

  /* Default direction is forward (POST_INC) starting at the beginning. */
  bool backward = false;
  bool direction_known = false;

  /* 1. Overlap & Direction Check using get_inner_reference.  Only a
     common base with constant offsets on both sides proves anything. */
  tree dest_expr = MEM_EXPR (blkdest);
  tree src_expr = MEM_EXPR (blksrc);

  if (dest_expr && src_expr)
    {
      poly_int64 d_bitsize, d_bitpos, s_bitsize, s_bitpos;
      tree d_offset_tree, s_offset_tree;
      machine_mode d_mode, s_mode;
      int d_unsignedp, d_reversep, d_volatilep;
      int s_unsignedp, s_reversep, s_volatilep;

      tree dest_base = get_inner_reference (dest_expr, &d_bitsize, &d_bitpos, &d_offset_tree,
					    &d_mode, &d_unsignedp, &d_reversep, &d_volatilep);
      tree src_base = get_inner_reference (src_expr, &s_bitsize, &s_bitpos, &s_offset_tree,
					   &s_mode, &s_unsignedp, &s_reversep, &s_volatilep);

      /* get_memory_rtx keeps the base object but clears MEM_OFFSET when
	 it strips an address expression, so an unknown offset proves
	 nothing.  */
      if (dest_base && src_base && dest_base == src_base
	  && (!d_offset_tree || TREE_CODE (d_offset_tree) == INTEGER_CST)
	  && (!s_offset_tree || TREE_CODE (s_offset_tree) == INTEGER_CST)
	  && d_bitpos.is_constant () && s_bitpos.is_constant ()
	  && MEM_OFFSET_KNOWN_P (blkdest) && MEM_OFFSET_KNOWN_P (blksrc))
	{
	  HOST_WIDE_INT d_off = d_bitpos.to_constant() / BITS_PER_UNIT;
	  HOST_WIDE_INT s_off = s_bitpos.to_constant() / BITS_PER_UNIT;

	  if (d_offset_tree)
	    d_off += TREE_INT_CST_LOW (d_offset_tree);
	  if (s_offset_tree)
	    s_off += TREE_INT_CST_LOW (s_offset_tree);

	  d_off += MEM_OFFSET (blkdest).to_constant();
	  s_off += MEM_OFFSET (blksrc).to_constant();

	  direction_known = true;
	  /* If destination is ahead of source and they overlap, switch to backward. */
	  if (d_off > s_off && d_off < s_off + size)
	    backward = true;
	}
    }

  /* Two distinct MEM_REFs can still be based on the same pointer.
     Limit the extra expansion to speed builds on the 68020 through
     68060.  TARGET_68020 alone would include CPU32.  With explicit
     strict alignment, even aligned pointers can give odd end addresses
     for a backward copy.  The library aligns the destination before it
     copies longs and the inline loop can't, so without a known
     alignment of 4 only short moves win: misaligned longs are slow on
     the 68060 in particular.  */
  int overlap_limit = align >= 4 ? 4096 : TUNE_68060 ? 64 : 256;
  if (may_overlap && !direction_known && IN_RANGE (size, 1, overlap_limit)
      && optimize >= 2 && !for_size
      && (m68k_cpu == m68020 || m68k_cpu == m68030
	  || m68k_cpu == m68040 || m68k_cpu == m68060)
      && !(TARGET_STRICT_ALIGNMENT
	   && (target_flags_explicit & MASK_STRICT_ALIGNMENT))
      && !MEM_VOLATILE_P (blkdest) && !MEM_VOLATILE_P (blksrc))
    {
      HOST_WIDE_INT d, s;
      tree dst_base = m68k_block_base (blkdest, &d);
      tree src_base = m68k_block_base (blksrc, &s);
      if (dst_base && dst_base == src_base && d != s
	  && IN_RANGE (d - s, 1 - size, size - 1))
	{
	  direction_known = true;
	  backward = d > s;
	}
    }

  if (may_overlap && !direction_known)
    return false;

  /* See m68k_emit_setmemsi: byte by byte below the 68020 when the
     block is byte aligned.  A backward copy of odd length starts its
     wide accesses at an odd address, which faults there too.  */
  const bool bytewise = align == 1 && !TARGET_68020;
  if (backward && (size & 1) && !bytewise && !TARGET_68020)
    return false;

  /* 2. Adjust starting pointers if copying backward.
     Two additional instructions are emitted here to calculate the end of the blocks. */
  if (backward)
    {
      regsrc = plus_constant(Pmode, regsrc, size);
      regdst = plus_constant(Pmode, regdst, size);
    }

  /* Temporary registers for auto-increment/decrement tracking. */
  src = gen_reg_rtx(SImode);
  rtx_insn *sinsn = emit_move_insn(src, regsrc);
  add_reg_note(sinsn, REG_INC, src);
  regsrc = src;

  dst = gen_reg_rtx(SImode);
  rtx_insn *dinsn = emit_move_insn(dst, regdst);
  add_reg_note(dinsn, REG_INC, dst);
  regdst = dst;

  /* 3. Dynamically generate either POST_INC or PRE_DEC MEM expressions. */
  if (bytewise)
    {
      src = gen_rtx_MEM(QImode, backward ? gen_rtx_PRE_DEC(SImode, regsrc)
                                         : gen_rtx_POST_INC(SImode, regsrc));
      dst = gen_rtx_MEM(QImode, backward ? gen_rtx_PRE_DEC(SImode, regdst)
                                         : gen_rtx_POST_INC(SImode, regdst));
    }
  else
    {
      rest = size % 4;
      size /= 4;

      src = gen_rtx_MEM(SImode, backward ? gen_rtx_PRE_DEC(SImode, regsrc)
                                         : gen_rtx_POST_INC(SImode, regsrc));
      dst = gen_rtx_MEM(SImode, backward ? gen_rtx_PRE_DEC(SImode, regdst)
                                         : gen_rtx_POST_INC(SImode, regdst));
    }

  /* nloops is -1 below one unrolled iteration; keep the comparisons
     signed.  When optimizing for size, a loop goes up to the 65536
     iterations of a 16-bit dbra counter.  A block copied byte by byte
     stops at 64 iterations as when optimizing for speed: memcpy aligns
     its pointers and moves longs, and a byte loop over kilobytes saves a
     few bytes of code for several times the run time.  */
  const HOST_WIDE_INT max_nloops
    = m68k_block_loop_max ("M68K_MOVMEMSI_MAX_NLOOPS",
			   for_size && !bytewise ? 65535 : 63);

  /* When optimizing for size, up to 7 moves go straight, as in
     m68k_emit_setmemsi, and more are a dbra loop.  The call to memcpy
     pushes three arguments, pops them again and clobbers all call-used
     registers, about 18 bytes and more.  A move through (An)+ or -(An)
     is 2 bytes; the loop adds the counter, 2 bytes with moveq up to 127
     iterations and 4 bytes above, and the 4-byte dbra (on ColdFire,
     subq.l and a branch, with a move.l of 6 bytes for a counter above
     127).  So one move per iteration is the shortest loop, 8 to 10
     bytes.  Four moves are 6 bytes more, still shorter than the call,
     and twice as fast on the 68040.  They are used when they leave no
     single moves behind the loop, and when two moves per iteration
     would need more iterations than the counter allows.  Otherwise the
     loop has two moves, 2 bytes more than one, and at most one single
     move follows it.  With one move per iteration dbra ran for every
     long.  A block that is copied byte by byte keeps four moves from
     65 bytes on, as before.  */
  /* -Oz asks for the smallest code: there the loop keeps one move, which
     leaves no single move behind it for any size, and takes four only
     when one move would need more iterations than the counter allows.  */
  const bool smallest = for_size && optimize_size > 1;

  if (for_size && size > 0 && size <= 7)
    n = size;
  else if (for_size
	   && ((!smallest && size % 4 == 0)
	       || (smallest || bytewise ? size - 1 : size / 2 - 1)
		  > max_nloops))
    n = 4;
  else if (for_size && !smallest)
    n = 2;

  int nloops = size / n - 1;

  if (nloops > max_nloops)
    return false;

  /* While the arguments of a call are pushed, a loop in the RTL is not
     possible, but the same loop as one insn is.  A struct that is passed
     by value is copied to the stack this way.  */
  const bool one_insn = nloops > 0 && !m68k_stack_level_allows_loop_p ();
  if (one_insn && (backward || TARGET_COLDFIRE))
    return false;

  int single = size % n;

  if (nloops == 0)
    single += n;
  else if (one_insn)
    {
      int unit = bytewise ? 1 : 4;
      emit_insn (gen_m68k_block_copy_loop (regdst, regsrc, regdst, regsrc,
					   GEN_INT ((nloops + 1) * n * unit),
					   GEN_INT (n), GEN_INT (unit)));
    }
  else if (nloops > 0)
    {
      rtx looplabel = gen_label_rtx ();
      rtx counter = m68k_block_loop_begin (nloops, looplabel);

      int count = n;
      while (count-- > 0)
        {
          rtx_insn *insn = emit_move_insn(dst, src);
          add_reg_note(insn, REG_INC, regsrc);
          add_reg_note(insn, REG_INC, regdst);
        }

      m68k_block_loop_end (counter, looplabel);
    }

  while (single-- > 0)
    {
      rtx_insn *insn = emit_move_insn(dst, src);
      add_reg_note(insn, REG_INC, regsrc);
      add_reg_note(insn, REG_INC, regdst);
    }

  /* Move trailing data (dynamically uses updated MEM expressions from above). */
  if (rest & 2)
    {
      src = gen_rtx_MEM(HImode, backward ? gen_rtx_PRE_DEC(SImode, regsrc)
                                         : gen_rtx_POST_INC(SImode, regsrc));
      dst = gen_rtx_MEM(HImode, backward ? gen_rtx_PRE_DEC(SImode, regdst)
                                         : gen_rtx_POST_INC(SImode, regdst));

      rtx_insn *insn = emit_move_insn(dst, src);
      add_reg_note(insn, REG_INC, regsrc);
      add_reg_note(insn, REG_INC, regdst);
    }

  if (rest & 1)
    {
      src = gen_rtx_MEM(QImode, backward ? gen_rtx_PRE_DEC(SImode, regsrc)
                                         : gen_rtx_POST_INC(SImode, regsrc));
      dst = gen_rtx_MEM(QImode, backward ? gen_rtx_PRE_DEC(SImode, regdst)
                                         : gen_rtx_POST_INC(SImode, regdst));

      rtx_insn *insn = emit_move_insn(dst, src);
      add_reg_note(insn, REG_INC, regsrc);
      add_reg_note(insn, REG_INC, regdst);
    }

  return true;
}
