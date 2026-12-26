/* PowerPC WarpOS target definitions for the SDK Newlib ABI.  */

#undef  MD_EXEC_PREFIX
#undef  MD_STARTFILE_PREFIX

#undef  PROCESSOR_DEFAULT
#define PROCESSOR_DEFAULT PROCESSOR_PPC604e

#undef  DEFAULT_ABI
#define DEFAULT_ABI ABI_V4

#undef  TARGET_DEFAULT
#define TARGET_DEFAULT 0

/* Keep jump tables in .text to reduce relocations.  */
#undef  JUMP_TABLES_IN_TEXT_SECTION
#define JUMP_TABLES_IN_TEXT_SECTION 1

/* The WarpOS linker script collects .eh_frame in the code hunk and
   the SDK registers it at startup.  Keep PC-relative frame references
   out of .data, which the loader places independently.  */
#undef EH_FRAME_THROUGH_COLLECT2

/* Match the SDK ABI for structure returns.  */
#undef  DEFAULT_PCC_STRUCT_RETURN
#define DEFAULT_PCC_STRUCT_RETURN 1

#undef DWARF2_UNWIND_INFO
#define DWARF2_UNWIND_INFO 1

#ifdef TARGET_BASEREL
#undef USE_TM_CLONE_REGISTRY
#define USE_TM_CLONE_REGISTRY 0
#endif

#undef  WCHAR_TYPE
#define WCHAR_TYPE "int"

#undef  WCHAR_TYPE_SIZE
#define WCHAR_TYPE_SIZE 32

#define IS_MCLIB(__MCL__)                                             \
  (warpos_mclib_name && strcmp(warpos_mclib_name, __MCL__) == 0)

#undef TARGET_OS_CPP_BUILTINS
#define TARGET_OS_CPP_BUILTINS()                                       \
  do                                                                   \
    {                                                                  \
      builtin_define_std ("__PPC__");                                  \
      builtin_define_std ("__powerpc__");                              \
      builtin_define_std ("__WARPOS__");                               \
      builtin_define_std ("__warpos__");                               \
      builtin_define_std ("AMIGA");                                    \
      builtin_define_std ("_AMIGA");                                   \
      builtin_define_std ("amigaos");                                  \
      builtin_define_std ("__amigaos__");                              \
      builtin_assert ("cpu=powerpc");                                  \
      builtin_assert ("machine=powerpc");                              \
      builtin_assert ("system=warpos");                                \
      if (IS_MCLIB ("ixemul"))                                         \
	{                                                              \
	  builtin_define_std ("ixemul");                               \
	  builtin_define_std ("__ixemul");                             \
	  builtin_define_std ("__ixemul__");                           \
	}                                                              \
      else if (IS_MCLIB ("libnix"))                                    \
	{                                                              \
	  builtin_define_std ("libnix");                               \
	  builtin_define_std ("__libnix");                             \
	  builtin_define_std ("__libnix__");                           \
	}                                                              \
      else if (!warpos_mclib_name || IS_MCLIB ("newlib"))              \
	{                                                              \
	  builtin_define_std ("newlib");                               \
	  builtin_define_std ("__newlib");                             \
	  builtin_define_std ("__newlib__");                           \
	}                                                              \
      builtin_define ("__saveds=__attribute__((__saveds__))");         \
      TARGET_OS_SYSV_CPP_BUILTINS ();                                  \
    }                                                                  \
  while (0)

#undef  CPP_SPEC
#define CPP_SPEC "%{posix: -D_POSIX_SOURCE} %(cpp_os_default)"

#undef CC1_SPEC
#define CC1_SPEC "%{G*} %(cc1_cpu)"\
"%{msdata: -msdata=default} \
%{mno-sdata: -msdata=none} \
%{profile: -p} \
%{faltivec:-maltivec -include altivec.h} %{fno-altivec:-mno-altivec} \
%<faltivec %<fno-altivec \
%{fvec:-maltivec -include altivec.h} %{fno-vec:-mno-altivec} \
%<fvec %<fno-vec "

#define SUB3TARGET_OVERRIDE_OPTIONS                                   \
do                                                                     \
{                                                                      \
  if (TARGET_ALTIVEC)                                                  \
  {                                                                    \
    rs6000_altivec_abi = 1;                                            \
    TARGET_ALTIVEC_VRSAVE = 1;                                         \
  }                                                                    \
  if (TARGET_RESIDENT)                                                 \
  {                                                                    \
    target_flags |= MASK_BASEREL;                                      \
  }                                                                    \
} while(0)

#undef ASM_OUTPUT_ALIGNED_DECL_LOCAL
#define ASM_OUTPUT_ALIGNED_DECL_LOCAL(FILE, DECL, NAME, SIZE, ALIGN)   \
do {                                                                   \
  if ((TARGET_BASEREL) && (DECL) && TREE_READONLY (DECL))              \
    {                                                                  \
      switch_to_section (readonly_data_section);                       \
      ASM_OUTPUT_ALIGN (FILE, exact_log2 (ALIGN / BITS_PER_UNIT));     \
      ASM_OUTPUT_LABEL (FILE, NAME);                                   \
      ASM_OUTPUT_SKIP (FILE, SIZE);                                    \
      if (!flag_inhibit_size_directive && (SIZE) > 0)                  \
       ASM_OUTPUT_SIZE_DIRECTIVE (FILE, NAME, SIZE);                   \
    }                                                                  \
  else if ((DECL) && rs6000_elf_in_small_data_p (DECL))                \
    {                                                                  \
      switch_to_section (sbss_section);                                \
      ASM_OUTPUT_ALIGN (FILE, exact_log2 (ALIGN / BITS_PER_UNIT));     \
      ASM_OUTPUT_LABEL (FILE, NAME);                                   \
      ASM_OUTPUT_SKIP (FILE, SIZE);                                    \
      if (!flag_inhibit_size_directive && (SIZE) > 0)                  \
       ASM_OUTPUT_SIZE_DIRECTIVE (FILE, NAME, SIZE);                   \
    }                                                                  \
  else                                                                 \
    {                                                                  \
      fprintf (FILE, "%s", LCOMM_ASM_OP);                              \
      assemble_name ((FILE), (NAME));                                  \
      fprintf ((FILE), "," HOST_WIDE_INT_PRINT_UNSIGNED ",%u\n",       \
	      (SIZE), (ALIGN) / BITS_PER_UNIT);                        \
    }                                                                  \
  ASM_OUTPUT_TYPE_DIRECTIVE (FILE, NAME, "object");                    \
} while (0)

#undef ASM_OUTPUT_ALIGNED_BSS
#define ASM_OUTPUT_ALIGNED_BSS(FILE, DECL, NAME, SIZE, ALIGN)          \
do {                                                                   \
  ASM_OUTPUT_ALIGNED_DECL_LOCAL (FILE, DECL, NAME, SIZE, ALIGN);       \
} while (0)

#undef  ASM_OUTPUT_ALIGNED_DECL_COMMON
#define ASM_OUTPUT_ALIGNED_DECL_COMMON(FILE, DECL, NAME, SIZE, ALIGN)  \
  do                                                                   \
    {                                                                  \
      if ((TARGET_BASEREL) && (DECL) && TREE_READONLY (DECL))          \
	fprintf ((FILE), "%s", READONLY_DATA_SECTION_ASM_OP );         \
      else                                                             \
	fprintf ((FILE), "%s", COMMON_ASM_OP);                         \
      assemble_name ((FILE), (NAME));                                  \
      fprintf ((FILE), "," HOST_WIDE_INT_PRINT_UNSIGNED ",%u\n",       \
	      (SIZE), (ALIGN) / BITS_PER_UNIT);                        \
    }                                                                  \
  while (0)

/* Search the relocatable SDK in the configured sysroot.  */
#undef  CPP_OS_DEFAULT_SPEC
#define CPP_OS_DEFAULT_SPEC "\
%{!nostdinc:-nostdinc \
-I%R/ppc-warpos/newlib/include \
%{!nostdinc++:-I%R/ppc-warpos/newlib/include/c++} \
-I%R/ppc-warpos/os-includeppc \
-I%R/ppc-warpos/include \
-I%R/ppc-warpos/include/sdl \
-I%R/ppc-warpos/netinclude \
-I%R/ppc-warpos/gcc-include} \
-D__PPC__ -DWARPUP -DNEWLIB"

#undef LINK_SPEC
#define LINK_SPEC "\
-L%R/ppc-warpos/newlib/lib/ -L%R/ppc-warpos/lib/ -Bstatic \
%{h*} %{v:-V} %{G*} \
%{Wl,*:%*} %{YP,*} %{R*} \
%{Qy:} %{!Qn:-Qy}"

#undef STARTFILE_SPEC
#define STARTFILE_SPEC "\
%R/ppc-warpos/lib/wosstart68k.o%s %R/ppc-warpos/lib/startupwos.o%s"

#undef ENDFILE_SPEC
#define ENDFILE_SPEC "\
%R/ppc-warpos/lib/end.o%s"

/* The hunk format cannot express a 16-bit relocation half, so everything must
   be built -mrelocatable.  This is the built-in equivalent of the warpup spec
   file's *self_spec:, and unlike a flag in CFLAGS a configure script cannot
   discard it.  -mno-relocatable still opts out.  */
#undef DRIVER_SELF_SPECS
#define DRIVER_SELF_SPECS "%{!mrelocatable:%{!mno-relocatable:-mrelocatable}}"

#undef LIBGCC_SPEC
#define LIBGCC_SPEC "%R/ppc-warpos/lib/libgccwos.a%s"

#undef LIB_SPEC
#define LIB_SPEC                                                       \
  "%{!woslibs:-lgccwos -lm -lglosswos -lcwos -lglosswos -lgccwos} "    \
  "%{woslibs:-lSDL_mixer -lmad -lFLAC -lvorbisfile -lvorbis -logg "    \
  "-lmikmod -lSDL_ttf -lfreetype -lbz2 -lSDL_Image -ltiff -lpng "      \
  "-lz -ljpeg -lSDL -lm -lgccwos -lglosswos -lcwos -lglosswos}"

#undef SUBTARGET_EXTRA_SPECS
#define SUBTARGET_EXTRA_SPECS                                          \
  {"cpp_os_default", CPP_OS_DEFAULT_SPEC},

#include "drel.h"

/* Use GNU as for the PowerPC ELF input objects.  */
#undef TARGET_GAS
#define TARGET_GAS 1

/* The WarpOS runtime needs emulated TLS.  */
#undef HAVE_AS_TLS
#define HAVE_AS_TLS 0
