/* Place the increments of pointers for auto-increment addressing.
   Copyright (C) 2026 Free Software Foundation, Inc.

This file is part of GCC.

GCC is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the
Free Software Foundation; either version 3, or (at your option) any
later version.

GCC is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with GCC; see the file COPYING3.  If not see
<http://www.gnu.org/licenses/>.  */

/* The RTL auto-inc-dec pass only combines a memory access and an increment
   in the same basic block, and ivopts places an increment without regard to
   accesses that follow later.  So a loop can end up as

     x = MEM[p];
     p' = p + 4;
     ...
     MEM[p' - 4] = x + y;

   or as

     MEM[p] = x;
     if (...)
       break;
     p' = p + 4;

   For each induction variable P whose increment is the size of an access to
   MEM[P] that every iteration does, this pass puts the increment directly
   behind the last such access, and adjusts the offsets of the others.  A
   load that is only modified and stored back moves to the modification, so
   that the two can become one read-modify-write instruction.  */

#include "config.h"
#include "system.h"
#include "coretypes.h"
#include "backend.h"
#include "tree.h"
#include "gimple.h"
#include "tree-pass.h"
#include "ssa.h"
#include "gimple-pretty-print.h"
#include "fold-const.h"
#include "gimple-iterator.h"
#include "gimplify.h"
#include "gimplify-me.h"
#include "tree-cfg.h"
#include "tree-dfa.h"
#include "tree-eh.h"
#include "cfgloop.h"
#include "tree-ssa-loop.h"
#include "tree-ssa.h"

namespace {

/* A use of the induction variable, or of the incremented one, as the base
   of a MEM_REF or TARGET_MEM_REF.  */

struct iv_access
{
  gimple *stmt;
  /* The MEM_REF or TARGET_MEM_REF.  */
  tree mem;
  /* The offset to the variable before the increment.  */
  offset_int offset;
  /* True if the base is the incremented variable.  */
  bool next_p;
};

/* An induction variable.  */

struct iv_info
{
  /* The variable at the start of an iteration, and NEXT = IV + STEP.  */
  tree iv;
  tree next;
  HOST_WIDE_INT step;
  gimple *inc;
  class loop *loop;

  auto_vec<iv_access, 8> accesses;
  /* Conversions of IV or NEXT to a pointer.  */
  auto_vec<gimple *, 8> casts;
  /* Other uses; the bool is true for NEXT.  */
  auto_vec<std::pair<use_operand_p, bool>, 8> others;
};

/* Return the MEM_REF or TARGET_MEM_REF at the base of REF if it has VAR and
   a constant offset as its address, or null.  */

static tree
mem_ref_based_on (tree ref, tree var)
{
  while (handled_component_p (ref))
    {
      /* An index or a variable size could use VAR as well.  */
      if (TREE_CODE (ref) != COMPONENT_REF
	  || TREE_OPERAND (ref, 2) != NULL_TREE)
	return NULL_TREE;
      ref = TREE_OPERAND (ref, 0);
    }
  if (TREE_CODE (ref) == MEM_REF && TREE_OPERAND (ref, 0) == var)
    return ref;
  /* Both have the base and the offset as their first operands.  */
  if (TREE_CODE (ref) == TARGET_MEM_REF
      && TMR_BASE (ref) == var
      && !TMR_INDEX (ref)
      && !TMR_INDEX2 (ref))
    return ref;
  return NULL_TREE;
}

/* Collect the uses of VAR in INFO.  NEXT_P is true if it is the incremented
   variable, and CAST_P if VAR is a conversion of it.  Return false if INFO
   can't be handled.  */

static bool
collect_uses (iv_info *info, tree var, bool next_p, bool cast_p)
{
  imm_use_iterator iter;
  use_operand_p use_p;
  FOR_EACH_IMM_USE_FAST (use_p, iter, var)
    {
      gimple *stmt = USE_STMT (use_p);
      if (is_gimple_debug (stmt) || stmt == info->inc)
	continue;

      if (gimple_assign_single_p (stmt))
	{
	  /* An aggregate copy could use VAR on both sides.  */
	  tree lhs = mem_ref_based_on (gimple_assign_lhs (stmt), var);
	  tree rhs = mem_ref_based_on (gimple_assign_rhs1 (stmt), var);
	  if (lhs && rhs)
	    return false;
	  tree mem = lhs ? lhs : rhs;
	  /* VAR can also be elsewhere in the other side of the copy.  */
	  if (mem
	      && gimple_assign_rhs1 (stmt) != var
	      && use_p->use == &TREE_OPERAND (mem, 0))
	    {
	      if (TREE_CODE (TREE_OPERAND (mem, 1)) != INTEGER_CST)
		return false;
	      offset_int off
		= offset_int::from (wi::to_wide (TREE_OPERAND (mem, 1)),
				    SIGNED);
	      if (next_p)
		off += info->step;
	      info->accesses.safe_push ({ stmt, mem, off, next_p });
	      continue;
	    }
	}

      if (!cast_p
	  && is_gimple_assign (stmt)
	  && CONVERT_EXPR_CODE_P (gimple_assign_rhs_code (stmt))
	  && POINTER_TYPE_P (TREE_TYPE (gimple_assign_lhs (stmt)))
	  && (TYPE_PRECISION (TREE_TYPE (gimple_assign_lhs (stmt)))
	      == TYPE_PRECISION (TREE_TYPE (var)))
	  && !SSA_NAME_OCCURS_IN_ABNORMAL_PHI (gimple_assign_lhs (stmt)))
	{
	  unsigned others = info->others.length ();
	  info->casts.safe_push (stmt);
	  if (!collect_uses (info, gimple_assign_lhs (stmt), next_p, true)
	      || info->others.length () != others)
	    return false;
	  continue;
	}

      info->others.safe_push ({ use_p, next_p });
    }
  return true;
}

/* Return the block in which USE_P needs its value.  */

static basic_block
use_block (use_operand_p use_p)
{
  gimple *stmt = USE_STMT (use_p);
  if (gphi *phi = dyn_cast <gphi *> (stmt))
    return gimple_phi_arg_edge (phi, PHI_ARG_INDEX_FROM_USE (use_p))->src;
  return gimple_bb (stmt);
}

/* Return true if STMT, which is in BB or for a PHI at the end of BB, always
   has POINT before it.  */

static bool
after_point_p (gimple *stmt, basic_block bb, gimple *point)
{
  if (bb == gimple_bb (point))
    return (gimple_code (stmt) == GIMPLE_PHI
	    || gimple_uid (stmt) > gimple_uid (point));
  return dominated_by_p (CDI_DOMINATORS, bb, gimple_bb (point));
}

/* Move STMT, which defines NAME, behind TO, or in front of it if BEFORE_P.
   In debug statements gsi_remove replaces NAME by what STMT computes.  That
   is right for those that do not have TO before them, where NAME is not
   available any more.  Behind TO it would be wrong for a load if the memory
   has changed since, so they keep NAME.  */

static void
move_definition (gimple *stmt, tree name, gimple *to, bool before_p)
{
  auto_vec<std::pair<gimple *, tree>, 8> values;
  imm_use_iterator iter;
  use_operand_p use_p;
  FOR_EACH_IMM_USE_FAST (use_p, iter, name)
    {
      gimple *use = USE_STMT (use_p);
      if (gimple_debug_bind_p (use)
	  && after_point_p (use, gimple_bb (use), to))
	values.safe_push ({ use, gimple_debug_bind_get_value (use) });
    }
  for (const auto &value : values)
    {
      gimple_debug_bind_reset_value (value.first);
      update_stmt (value.first);
    }

  gimple_stmt_iterator from = gsi_for_stmt (stmt);
  gimple_stmt_iterator gsi = gsi_for_stmt (to);
  if (before_p)
    gsi_move_before (&from, &gsi);
  else
    gsi_move_after (&from, &gsi);

  for (const auto &value : values)
    {
      gimple_debug_bind_set_value (value.first, value.second);
      update_stmt (value.first);
    }
}

/* Let debug statements that use the result of the conversion CAST convert its
   operand themselves, so that CAST can be removed.  gsi_remove could put a
   debug temporary in the place of CAST, which can be in front of the
   increment that CAST uses.  */

static void
convert_in_debug_uses (gimple *cast)
{
  tree name = gimple_assign_lhs (cast);
  imm_use_iterator iter;
  use_operand_p use_p;
  gimple *stmt;
  FOR_EACH_IMM_USE_STMT (stmt, iter, name)
    if (gimple_debug_bind_p (stmt))
      {
	FOR_EACH_IMM_USE_ON_STMT (use_p, iter)
	  SET_USE (use_p, build1 (NOP_EXPR, TREE_TYPE (name),
				  gimple_assign_rhs1 (cast)));
	update_stmt (stmt);
      }
}

/* Add the blocks to BLOCKS that can be reached from an exit of LOOP that has
   POINT before it, without going through LOOP again.  The definition of a
   variable of LOOP reaches only those that its header dominates.  POINT is
   in every iteration that goes on, so an exit that POINT does not dominate
   never has it before it.  */

static void
find_blocks_left_behind (class loop *loop, gimple *point, bitmap blocks)
{
  auto_vec<basic_block, 16> worklist;
  auto visit = [&] (basic_block bb)
    {
      if (!flow_bb_inside_loop_p (loop, bb)
	  && dominated_by_p (CDI_DOMINATORS, bb, loop->header)
	  && bitmap_set_bit (blocks, bb->index))
	worklist.safe_push (bb);
    };

  auto_vec<edge> exits = get_loop_exit_edges (loop);
  for (edge e : exits)
    if (dominated_by_p (CDI_DOMINATORS, e->src, gimple_bb (point)))
      visit (e->dest);
  while (!worklist.is_empty ())
    {
      edge e;
      edge_iterator ei;
      FOR_EACH_EDGE (e, ei, worklist.pop ()->succs)
	visit (e->dest);
    }
}

/* Prepare the debug statements that use the variable of INFO for its increment
   behind POINT.  Both variables usually share a register, so the location of
   the one before the increment is wrong behind it.  Compute it from the
   incremented one there.  */

static void
adjust_debug_uses (iv_info *info, gimple *point)
{
  auto_bitmap left_behind;
  bool left_behind_p = false;
  for (tree name : { info->iv, info->next })
    {
      imm_use_iterator iter;
      use_operand_p use_p;
      gimple *stmt;
      FOR_EACH_IMM_USE_STMT (stmt, iter, name)
	{
	  if (!gimple_debug_bind_p (stmt))
	    continue;
	  basic_block bb = gimple_bb (stmt);
	  if (after_point_p (stmt, bb, point))
	    {
	      if (name == info->next)
		continue;
	      tree type = TREE_TYPE (name);
	      tree value
		= (POINTER_TYPE_P (type)
		   ? build2 (POINTER_PLUS_EXPR, type, info->next,
			     size_int (-info->step))
		   : build2 (PLUS_EXPR, type, info->next,
			     build_int_cst (type, -info->step)));
	      FOR_EACH_IMM_USE_ON_STMT (use_p, iter)
		SET_USE (use_p, unshare_expr (value));
	    }
	  /* In the loop the increment is still to come.  */
	  else if (flow_bb_inside_loop_p (info->loop, bb))
	    continue;
	  else
	    {
	      /* It did not happen if every way here leaves the loop in front
		 of it.  Otherwise it depends on the way.  */
	      if (!left_behind_p)
		{
		  find_blocks_left_behind (info->loop, point, left_behind);
		  left_behind_p = true;
		}
	      if (!bitmap_bit_p (left_behind, bb->index))
		continue;
	      gimple_debug_bind_reset_value (stmt);
	    }
	  update_stmt (stmt);
	}
    }
}

/* Return true if the increment of INFO can go behind POINT: the variable must
   not be live behind it, and the incremented one is only available there.  */

static bool
uses_allow_point_p (iv_info *info, gimple *point)
{
  for (const auto &use : info->others)
    {
      basic_block bb = use_block (use.first);
      bool after = after_point_p (USE_STMT (use.first), bb, point);
      if (use.second != after
	  || (!use.second && !flow_bb_inside_loop_p (info->loop, bb)))
	return false;
    }
  for (const iv_access &access : info->accesses)
    {
      basic_block bb = gimple_bb (access.stmt);
      if (!flow_bb_inside_loop_p (info->loop, bb)
	  && !after_point_p (access.stmt, bb, point))
	return false;
    }
  return true;
}

/* Return true if ACCESS can take the increment: it has the size of the step,
   uses the variable without an offset and happens in every iteration that
   goes on.  */

static bool
autoinc_access_p (iv_info *info, const iv_access &access)
{
  tree ref = (gimple_store_p (access.stmt)
	      ? gimple_assign_lhs (access.stmt)
	      : gimple_assign_rhs1 (access.stmt));
  basic_block bb = gimple_bb (access.stmt);
  machine_mode mode = TYPE_MODE (TREE_TYPE (ref));
  return (access.offset == 0
	  && ref == access.mem
	  && mode != BLKmode
	  && known_eq (GET_MODE_SIZE (mode), info->step)
	  && !TREE_THIS_VOLATILE (ref)
	  && !stmt_ends_bb_p (access.stmt)
	  && bb->loop_father == info->loop
	  && dominated_by_p (CDI_DOMINATORS, info->loop->latch, bb));
}

/* If the value that STORE stores is a modification of what a load before it
   gets from the same address, and nothing else needs that, move the load
   to the modification if that is in the same block.  In another one the load
   might not happen in every iteration any more, so that it could not take the
   increment.  INFO has the accesses of the same variable.  */

static bool
sink_modified_load (iv_info *info, const iv_access &store)
{
  tree val = gimple_assign_rhs1 (store.stmt);
  if (TREE_CODE (val) != SSA_NAME || !has_single_use (val))
    return false;
  gimple *op = SSA_NAME_DEF_STMT (val);
  if (!is_gimple_assign (op)
      || gimple_bb (op)->loop_father != gimple_bb (store.stmt)->loop_father)
    return false;

  switch (gimple_assign_rhs_code (op))
    {
    case PLUS_EXPR:
    case MINUS_EXPR:
    case BIT_AND_EXPR:
    case BIT_IOR_EXPR:
    case BIT_XOR_EXPR:
      break;
    default:
      return false;
    }

  for (const iv_access &load : info->accesses)
    {
      if (!gimple_assign_load_p (load.stmt)
	  || load.offset != store.offset
	  || load.mem != gimple_assign_rhs1 (load.stmt)
	  || TREE_THIS_VOLATILE (load.mem)
	  || stmt_ends_bb_p (load.stmt)
	  || gimple_vuse (load.stmt) != gimple_vuse (store.stmt)
	  || !types_compatible_p (TREE_TYPE (load.mem), TREE_TYPE (store.mem)))
	continue;
      tree lhs = gimple_assign_lhs (load.stmt);
      if (TREE_CODE (lhs) != SSA_NAME
	  || gimple_bb (load.stmt) != gimple_bb (op)
	  || !has_single_use (lhs)
	  || SSA_NAME_OCCURS_IN_ABNORMAL_PHI (lhs)
	  || (lhs != gimple_assign_rhs1 (op)
	      && (lhs != gimple_assign_rhs2 (op)
		  || gimple_assign_rhs_code (op) == MINUS_EXPR)))
	continue;

      if (dump_file && (dump_flags & TDF_DETAILS))
	{
	  fprintf (dump_file, "Moving the load to its modification: ");
	  print_gimple_stmt (dump_file, load.stmt, 0, TDF_SLIM);
	}
      move_definition (load.stmt, lhs, op, true);
      /* The order in other blocks does not change.  */
      basic_block bb = gimple_bb (op);
      renumber_gimple_stmt_uids_in_blocks (&bb, 1);
      return true;
    }
  return false;
}

/* Return true if an instruction for CODE can have a value from memory as an
   operand.  Others gain nothing from a load right in front of them, and some,
   such as ABS_EXPR, can become a jump, which would separate the load from an
   increment behind them.  */

static bool
memory_operand_code_p (tree_code code)
{
  switch (code)
    {
    CASE_CONVERT:
    case PLUS_EXPR:
    case POINTER_PLUS_EXPR:
    case MINUS_EXPR:
    case MULT_EXPR:
    case BIT_AND_EXPR:
    case BIT_IOR_EXPR:
    case BIT_XOR_EXPR:
      return true;

    default:
      return false;
    }
}

/* Return the statement that the increment of INFO goes behind if POINT is the
   access that can take it.  That is POINT, or if POINT is a load, the only
   use of its value: an increment between the two would keep the load from
   becoming an operand of that.  */

static gimple *
increment_position (iv_info *info, gimple *point)
{
  tree lhs = gimple_assign_lhs (point);
  use_operand_p use_p;
  gimple *op;
  if (TREE_CODE (lhs) != SSA_NAME
      || !single_imm_use (lhs, &use_p, &op)
      || !is_gimple_assign (op)
      || gimple_store_p (op)
      || gimple_bb (op) != gimple_bb (point)
      || stmt_ends_bb_p (op)
      || !memory_operand_code_p (gimple_assign_rhs_code (op)))
    return point;

  /* If OP modifies another value from memory that is stored again, that is
     its memory operand, and the increment would come between OP and the
     store.  */
  use_operand_p store_use;
  gimple *store;
  tree other = NULL_TREE;
  if (gimple_num_ops (op) == 3)
    other = (gimple_assign_rhs1 (op) == lhs
	     ? gimple_assign_rhs2 (op) : gimple_assign_rhs1 (op));
  if (other
      && TREE_CODE (other) == SSA_NAME
      && gimple_assign_load_p (SSA_NAME_DEF_STMT (other))
      && single_imm_use (gimple_assign_lhs (op), &store_use, &store)
      && gimple_store_p (store))
    return point;

  /* Nothing in between may use the variable, before or after the
     increment.  */
  auto between_p = [=] (gimple *stmt)
    {
      return (gimple_code (stmt) != GIMPLE_PHI
	      && gimple_bb (stmt) == gimple_bb (point)
	      && gimple_uid (stmt) > gimple_uid (point)
	      && gimple_uid (stmt) <= gimple_uid (op));
    };
  for (const iv_access &access : info->accesses)
    if (between_p (access.stmt))
      return point;
  for (const auto &use : info->others)
    if (between_p (USE_STMT (use.first)))
      return point;
  return op;
}

/* Put the increment of INFO behind the statement POINT, and make every
   access use the variable that is live there.  */

static void
place_increment (iv_info *info, gimple *point)
{
  if (dump_file && (dump_flags & TDF_DETAILS))
    {
      fprintf (dump_file, "Placing ");
      print_gimple_stmt (dump_file, info->inc, 0, TDF_SLIM);
      fprintf (dump_file, "  after ");
      print_gimple_stmt (dump_file, point, 0, TDF_SLIM);
    }

  gimple *position = increment_position (info, point);

  /* No access uses the conversions any more when the increment has moved.  */
  for (gimple *cast : info->casts)
    convert_in_debug_uses (cast);
  adjust_debug_uses (info, position);

  move_definition (info->inc, info->next, position, false);
  gimple_set_uid (info->inc, gimple_uid (position));

  /* One conversion for each variable and type is enough; the accesses are
     all where it is available.  */
  struct converted { bool next_p; tree type; tree name; };
  auto_vec<converted, 4> names;
  for (iv_access &access : info->accesses)
    {
      bool next_p = (access.stmt != point
		     && after_point_p (access.stmt, gimple_bb (access.stmt),
				       point));
      tree type = TREE_TYPE (TREE_OPERAND (access.mem, 0));
      tree base = next_p ? info->next : info->iv;
      if (!useless_type_conversion_p (type, TREE_TYPE (base)))
	{
	  tree name = NULL_TREE;
	  for (const converted &c : names)
	    if (c.next_p == next_p && c.type == type)
	      name = c.name;
	  if (!name)
	    {
	      name = make_ssa_name (type);
	      gassign *cast = gimple_build_assign (name, NOP_EXPR, base);
	      if (next_p)
		{
		  gimple_stmt_iterator gsi = gsi_for_stmt (info->inc);
		  gsi_insert_after (&gsi, cast, GSI_NEW_STMT);
		  gimple_set_uid (cast, gimple_uid (info->inc));
		}
	      else
		{
		  gimple_stmt_iterator gsi
		    = gsi_after_labels (info->loop->header);
		  gsi_insert_before (&gsi, cast, GSI_SAME_STMT);
		  gimple_set_uid (cast, 0);
		}
	      names.safe_push ({ next_p, type, name });
	    }
	  base = name;
	}

      offset_int off = access.offset;
      if (next_p)
	off -= info->step;
      tree offtype = TREE_TYPE (TREE_OPERAND (access.mem, 1));
      TREE_OPERAND (access.mem, 0) = base;
      TREE_OPERAND (access.mem, 1) = wide_int_to_tree (offtype, off);
      update_stmt (access.stmt);
    }

  /* The conversions that were there have no uses any more, except in debug
     statements.  Those with other uses are not in CASTS.  */
  for (gimple *cast : info->casts)
    {
      gimple_stmt_iterator gsi = gsi_for_stmt (cast);
      gsi_remove (&gsi, true);
      release_defs (cast);
    }
}

/* Return true if the auto-inc-dec pass can combine POINT with the increment
   of INFO where that is: in the same block, with no access to the variable
   in between.  Moving it could then only separate a load from the operation
   that it could be an operand of.  */

static bool
reachable_increment_p (iv_info *info, gimple *point)
{
  basic_block bb = gimple_bb (point);
  if (gimple_bb (info->inc) != bb
      || gimple_uid (info->inc) <= gimple_uid (point))
    return false;
  for (const iv_access &access : info->accesses)
    if (access.stmt != point
	&& gimple_bb (access.stmt) == bb
	&& gimple_uid (access.stmt) > gimple_uid (point)
	&& gimple_uid (access.stmt) < gimple_uid (info->inc))
      return false;
  return true;
}

/* Handle the induction variable that PHI in the header of LOOP defines.
   Return true if something changed.  */

static bool
process_iv (class loop *loop, gphi *phi)
{
  iv_info info;
  info.loop = loop;
  info.iv = gimple_phi_result (phi);
  info.next = PHI_ARG_DEF_FROM_EDGE (phi, loop_latch_edge (loop));
  if (TREE_CODE (info.next) != SSA_NAME
      || SSA_NAME_OCCURS_IN_ABNORMAL_PHI (info.iv)
      || SSA_NAME_OCCURS_IN_ABNORMAL_PHI (info.next)
      || !(INTEGRAL_TYPE_P (TREE_TYPE (info.iv))
	   || POINTER_TYPE_P (TREE_TYPE (info.iv)))
      || TYPE_PRECISION (TREE_TYPE (info.iv)) != POINTER_SIZE)
    return false;

  info.inc = SSA_NAME_DEF_STMT (info.next);
  if (!is_gimple_assign (info.inc)
      || (gimple_assign_rhs_code (info.inc) != PLUS_EXPR
	  && gimple_assign_rhs_code (info.inc) != POINTER_PLUS_EXPR)
      || gimple_assign_rhs1 (info.inc) != info.iv
      || !tree_fits_uhwi_p (gimple_assign_rhs2 (info.inc))
      /* With -ftrapv the loop could be left before the overflow.  */
      || gimple_could_trap_p (info.inc)
      || gimple_bb (info.inc)->loop_father != loop)
    return false;
  unsigned HOST_WIDE_INT step = tree_to_uhwi (gimple_assign_rhs2 (info.inc));
  if (step == 0 || step > UNITS_PER_WORD)
    return false;
  info.step = step;

  if (!collect_uses (&info, info.iv, false, false)
      || !collect_uses (&info, info.next, true, false))
    return false;

  /* The accesses that can take the increment are in every iteration, so one
     of them is the last.  */
  gimple *point = NULL;
  for (const iv_access &access : info.accesses)
    if (autoinc_access_p (&info, access)
	&& (!point
	    || after_point_p (access.stmt, gimple_bb (access.stmt), point)))
      point = access.stmt;
  if (!point)
    return false;

  if (!uses_allow_point_p (&info, point))
    return false;

  bool changed = false;
  for (const iv_access &access : info.accesses)
    if (gimple_store_p (access.stmt)
	&& access.mem == gimple_assign_lhs (access.stmt))
      changed |= sink_modified_load (&info, access);

  /* POINT can be a load that has just moved behind another use.  */
  if (!reachable_increment_p (&info, point)
      && (!changed || uses_allow_point_p (&info, point)))
    {
      place_increment (&info, point);
      changed = true;
    }
  return changed;
}

const pass_data pass_data_place_increments =
{
  GIMPLE_PASS, /* type */
  "autoinc", /* name */
  OPTGROUP_LOOP, /* optinfo_flags */
  TV_TREE_LOOP_IVOPTS, /* tv_id */
  ( PROP_cfg | PROP_ssa ), /* properties_required */
  0, /* properties_provided */
  0, /* properties_destroyed */
  0, /* todo_flags_start */
  0, /* todo_flags_finish */
};

class pass_place_increments : public gimple_opt_pass
{
public:
  pass_place_increments (gcc::context *ctxt)
    : gimple_opt_pass (pass_data_place_increments, ctxt)
  {}

  bool gate (function *) final override
  {
    return optimize > 0 && param_place_increments;
  }
  unsigned int execute (function *) final override;
};

unsigned int
pass_place_increments::execute (function *fun)
{
  loop_optimizer_init (AVOID_CFG_MODIFICATIONS);
  if (number_of_loops (fun) <= 1)
    {
      loop_optimizer_finalize ();
      return 0;
    }

  calculate_dominance_info (CDI_DOMINATORS);
  renumber_gimple_stmt_uids (fun);
  for (auto loop : loops_list (fun, LI_FROM_INNERMOST))
    {
      /* AVOID_CFG_MODIFICATIONS leaves loops with more than one latch.  */
      if (!loop->latch)
	continue;
      auto_vec<gphi *, 8> phis;
      for (gphi_iterator gsi = gsi_start_phis (loop->header);
	   !gsi_end_p (gsi); gsi_next (&gsi))
	if (!virtual_operand_p (gimple_phi_result (gsi.phi ())))
	  phis.safe_push (gsi.phi ());
      for (gphi *phi : phis)
	process_iv (loop, phi);
    }
  loop_optimizer_finalize ();
  return 0;
}

} // anon namespace

gimple_opt_pass *
make_pass_place_increments (gcc::context *ctxt)
{
  return new pass_place_increments (ctxt);
}
