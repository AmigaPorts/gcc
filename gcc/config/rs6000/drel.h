#define SUBTARGET_ATTRIBUTE_TABLE \
  { "saveds", 0, 0, false, true, true, false, drel_handle_saveds_attribute, NULL }


#define RS6000_DREL 1
#undef RS6000_SAVE_R13
#define RS6000_SAVE_R13 TARGET_BASEREL
#undef RS6000_BASEREL_RELOC
#define RS6000_BASEREL_RELOC "drel"
#undef RS6000_BASEREL_REGNO
#define RS6000_BASEREL_REGNO 13
#undef RS6000_RESTORE_ATTRIBUTE
#define RS6000_RESTORE_ATTRIBUTE "saveds"
#undef RS6000_LEGITIMIZE_BASEREL_ADDRESS
#define RS6000_LEGITIMIZE_BASEREL_ADDRESS drel_legitimize_baserel_address
#undef RS6000_BASEREL_OPERAND_P
#define RS6000_BASEREL_OPERAND_P(X) drel_baserel_operand (X)


#define SYMBOL_FLAG_DREL_BASEREL (SYMBOL_FLAG_MACH_DEP << 0)
#define SYMBOL_REF_DREL_BASEREL_P(RTX) \
  (GET_CODE (RTX) == SYMBOL_REF && ((SYMBOL_REF_FLAGS (RTX) & SYMBOL_FLAG_DREL_BASEREL) != 0))


/* Do not try to mix normal/baserel32 pch files */
#undef TARGET_CHECK_PCH_TARGET_FLAGS
#define TARGET_CHECK_PCH_TARGET_FLAGS drel_check_pch_target_flags

/* Do not use anchors for brel ref objects */
#undef TARGET_USE_ANCHORS_FOR_SYMBOL_P
#define TARGET_USE_ANCHORS_FOR_SYMBOL_P drel_use_anchors_for_symbol_p

#undef TARGET_ASM_SELECT_SECTION
#define TARGET_ASM_SELECT_SECTION rs6000_drel_select_section

#undef TARGET_ASM_UNIQUE_SECTION
#define TARGET_ASM_UNIQUE_SECTION rs6000_drel_unique_section
