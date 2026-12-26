#ifndef GCC_DREL_PROTOS_H
#define GCC_DREL_PROTOS_H

extern const char *drel_check_pch_target_flags (int old_flags);

#ifdef RTX_CODE

extern rtx drel_legitimize_baserel_address(rtx);
extern rtx drel_legitimize_baserel_address_in_place(rtx, rtx);
extern bool drel_baserel_operand(rtx);
extern bool drel_baserel_referenced_p (rtx);
extern bool drel_use_anchors_for_symbol_p (const_rtx);

#ifdef TREE_CODE
extern tree drel_handle_saveds_attribute (tree *, tree, tree, int, bool*);
#endif /* TREE_CODE */

#endif /* RTX_CODE */

#endif /* GCC_DREL_PROTOS_H */
