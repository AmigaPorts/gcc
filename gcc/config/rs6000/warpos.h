/* PowerPC WarpOS target definitions for the SDK Newlib ABI.  */

#define TARGET_WARPOS 1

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

#undef USE_TM_CLONE_REGISTRY
#define USE_TM_CLONE_REGISTRY 0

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

/* Local Objective-C catch types use .LDFCM references.  Put them in
   separate sections so the linker can collect them in the same hunk
   as the exception tables, as required for PC-relative relocations.  */
#define SUB3TARGET_OVERRIDE_OPTIONS                                   \
  do                                                                  \
    {                                                                 \
      if (TARGET_ALTIVEC)                                             \
	{                                                             \
	  rs6000_altivec_abi = 1;                                     \
	  TARGET_ALTIVEC_VRSAVE = 1;                                  \
	}                                                             \
      if (flag_objc_exceptions && !OPTION_SET_P (flag_data_sections))  \
	flag_data_sections = 1;                                       \
    }                                                                 \
  while (0)

/* Use the compiler's own headers before the SDK, which ships an older
   set of Objective-C headers.  Only the SDK directories follow --sysroot.
   Let the preprocessor handle -nostdinc and -nostdinc++ normally.  */
#undef INCLUDE_DEFAULTS
#define INCLUDE_DEFAULTS                                              \
  {                                                                   \
    { GCC_INCLUDE_DIR, "GCC", 0, 0, 0, 0 },                           \
    { "/ppc-warpos/newlib/include", 0, 0, 1, 1, 0 },                   \
    { "/ppc-warpos/newlib/include/c++", 0, 1, 1, 1, 0 },               \
    { "/ppc-warpos/os-includeppc", 0, 0, 1, 1, 0 },                    \
    { "/ppc-warpos/include", 0, 0, 1, 1, 0 },                          \
    { "/ppc-warpos/include/sdl", 0, 0, 1, 1, 0 },                      \
    { "/ppc-warpos/netinclude", 0, 0, 1, 1, 0 },                       \
    { "/ppc-warpos/gcc-include", 0, 0, 1, 1, 0 },                      \
    { 0, 0, 0, 0, 0, 0 }                                             \
  }

#undef CPP_OS_DEFAULT_SPEC
#define CPP_OS_DEFAULT_SPEC "-D__PPC__ -DWARPUP -DNEWLIB"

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
#undef SUBTARGET_DRIVER_SELF_SPECS
#define SUBTARGET_DRIVER_SELF_SPECS                                   \
  "%{mbaserel32|mresident32:%eWarpOS does not support DREL addressing}", \
  "%{!mrelocatable:%{!mno-relocatable:-mrelocatable}}"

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

/* WarpOS SDK callbacks use __saveds.  The relocatable ABI needs no
   data-base register restored on entry.  */
#define SUBTARGET_ATTRIBUTE_TABLE \
  { "saveds", 0, 0, false, true, true, false, NULL, NULL }

/* Use GNU as for the PowerPC ELF input objects.  */
#undef TARGET_GAS
#define TARGET_GAS 1

/* The WarpOS runtime needs emulated TLS.  */
#undef HAVE_AS_TLS
#define HAVE_AS_TLS 0
