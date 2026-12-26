#include "config.h"
#include "system.h"
#include "coretypes.h"
#include "diagnostic-core.h"
#include "tm.h"
#include "memmodel.h"
#include "profile-count.h"
#include "rtl.h"
#include "regs.h"
#include "hard-reg-set.h"
#include "insn-config.h"
#include "conditions.h"
#include "insn-attr.h"
#include "flags.h"
#include "recog.h"
#include "obstack.h"
#include "symtab.h"
#include "tree.h"
#include "expr.h"
#include "optabs.h"
#include "except.h"
#include "function.h"
#include "output.h"
#include "tm_p.h"
#include "fold-const.h"
#include "langhooks.h"
#include "explow.h"
#include "emit-rtl.h"
#include "stringpool.h"
#include "attribs.h"

#include "rtl-iter.h"
#include "target.h"
#include "varasm.h"
#ifdef __MORPHOS__
#define STACKSIZE 2097152
#define str(s) #s
#define sstr(s) str(s)
asm("\n"
"        .section \".rodata\"\n"
"        .align  2\n"
"        .globl  __stack\n"
"        .ascii  \"StCk\"\n"        /* Magic cookie */
"__stack:\n"
"        .long   " sstr(STACKSIZE) "\n"
"        .ascii  \"sTcK\"\n"        /* Magic cookie */
"        .section \".text\"\n"
"        .align  2\n"
);
#endif

/* Generate an @drel@ha / @drel@l pair relative to the data base in r13.
   Reload can request this after pseudo creation has been disabled.  */
rtx
drel_legitimize_baserel_address_in_place (rtx addr, rtx dest)
{
  emit_insn (gen_elf_base_high (dest, gen_rtx_REG (Pmode, 13), addr));
  emit_insn (gen_elf_base_low (dest, dest, addr));
  return dest;
}

rtx
drel_legitimize_baserel_address (rtx addr)
{
  return drel_legitimize_baserel_address_in_place (addr, gen_reg_rtx (Pmode));
}

bool
drel_baserel_operand (rtx x)
{
  if (!TARGET_BASEREL)
    return false;

  if (GET_CODE (x) == LO_SUM)
    x = XEXP (x, 1);
  if (GET_CODE (x) == CONST && GET_CODE (XEXP (x, 0)) == PLUS
      && CONST_INT_P (XEXP (XEXP (x, 0), 1)))
    x = XEXP (XEXP (x, 0), 0);
  return SYMBOL_REF_DREL_BASEREL_P (x);
}

bool
drel_baserel_referenced_p (rtx x)
{
  if (!TARGET_BASEREL)
    return false;

  subrtx_iterator::array_type array;
  FOR_EACH_SUBRTX (iter, array, x, ALL)
    if (SYMBOL_REF_DREL_BASEREL_P (*iter))
      return true;
  return false;
}

tree
drel_handle_saveds_attribute (tree *node, tree name, tree, int,
			      bool *no_add_attrs)
{
  if (!FUNC_OR_METHOD_TYPE_P (*node) && TREE_CODE (*node) != FIELD_DECL
      && TREE_CODE (*node) != TYPE_DECL)
    {
      warning (OPT_Wattributes, "%qE attribute only applies to functions", name);
      *no_add_attrs = true;
    }
  return NULL_TREE;
}

bool
drel_use_anchors_for_symbol_p (const_rtx symbol)
{
  if (TARGET_BASEREL && SYMBOL_REF_DREL_BASEREL_P (symbol))
    return false;
  return default_use_anchors_for_symbol_p (symbol);
}

const char *
drel_check_pch_target_flags (int old_flags)
{
  if ((old_flags ^ target_flags) & MASK_BASEREL)
    return "created and used with different setting of -mbaserel32";
  return NULL;
}
