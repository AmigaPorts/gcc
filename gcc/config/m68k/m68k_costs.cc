/* m68k-costs.cc - m68k RTX cost model.

   Per-family tables (speed, size) select the cost model for the active
   CPU. Five families have tables:

     68000/010                    2-cycle shifts, no cache
     68020, -m68020-40            Volamos
     68030                        real A3000 hardware
     68040                        barrel shifter, caches
     68060, -m68020-60            superscalar, deeper pipeline

   The values were derived by CMA-ES tuning against a benchmark suite
   executed on a cycle-accurate simulator, with a harness that is not
   part of GCC.

   A compiler built with M68K_SWITCHES_MODE reads overrides for the
   active tables from the file that the M68K_COSTS_FILE environment
   variable names, for tuning and diagnostics. A release compiler does
   not. The .txt format is not stable and may change between GCC
   releases. */

#define IN_TARGET_CODE 1

#include "config.h"
#include "system.h"
#include "coretypes.h"
#include "backend.h"
#include "cfghooks.h"
#include "tree.h"
#include "rtl.h"

#define USE_MOVQ(i)	((unsigned) ((i) + 128) <= 255)

/* ============================================
   Cost index enum - order must match cost_map[]
   ============================================ */
enum m68k_cost_idx {
    IDX_REG_SRC,
    IDX_REG_DST,
    IDX_MEM_REG,
    IDX_MEM_PLUS_REG_DISP,
    IDX_MEM_PLUS_REG_REG,
    IDX_MEM_OTHER,
    IDX_CONST_INT_Q,
    IDX_CONST_INT_W,
    IDX_CONST_INT_L_1,
    IDX_CONST_INT_L_2,
    IDX_SYMBOL,
    IDX_PLUS_REG_REG,
    IDX_PLUS_REG_CONSTQ,
    IDX_PLUS_REG_CONSTW,
    IDX_PLUS_REG_CONSTL,
    IDX_PLUS_OTHER,
    IDX_LOGIC_REG_CONST,
    IDX_SHIFT_CONST,
    IDX_SHIFT_CONST_W,
    IDX_BRANCH,
    IDX_SET_REG_REG,
    IDX_CALL_OTHER,
    IDX_DIV_L,
    IDX_DIV_W,
    IDX_ADD_L,
    IDX_SUB_L,
    IDX_MOVEQ,
    IDX_LSL_SHIFT,
    IDX_LSL_SHIFT_STEP,

    /* SBF structural constants */
    IDX_MEM_LONG_EXTRA,
    IDX_MEM_PREDEC_EXTRA,
    IDX_CLR_LONG_PENALTY,
    IDX_CLR_WORD_PENALTY,
    IDX_PLUS_LEA_OFFSET,
    IDX_PLUS_LONG_EXTRA,
    IDX_PLUS_SHORT_EXTRA,
    IDX_LOGIC_LONG_EXTRA,
    IDX_LOGIC_WORD_EXTRA,
    IDX_MULT_68000_BASE,
    IDX_MULT_68000_BITS,
    IDX_MULT_68000_TRANS,
    IDX_MULT_68000_WORD_BASE,
    IDX_MULT_68000_LONG_MUL,
    IDX_MULT_68000_WORD_MUL,
    IDX_EXTEND_EXTRA,

    IDX_COUNT
};

/* Runtime table buffers. The active pair is selected once in
   m68k_select_cost_tables(), then overridden from M68K_COSTS_FILE if set. */
static int cost_speed_68000_10[IDX_COUNT];
static int cost_size_68000_10[IDX_COUNT];

static int cost_speed_68020[IDX_COUNT];
static int cost_size_68020[IDX_COUNT];

static int cost_speed_68030[IDX_COUNT];
static int cost_size_68030[IDX_COUNT];

static int cost_speed_68040[IDX_COUNT];
static int cost_size_68040[IDX_COUNT];

static int cost_speed_68060[IDX_COUNT];
static int cost_size_68060[IDX_COUNT];

static inline void
set_cost (int t[IDX_COUNT], enum m68k_cost_idx idx, int val)
{
    t[idx] = val;
}

/* ============================================
   68000/010 - SPEED
   SBF baseline, CMA-ES tuned
   ============================================ */
static void
init_cost_speed_68000 (int t[IDX_COUNT])
{
    for (int i = 0; i < IDX_COUNT; ++i) t[i] = 0;

    set_cost (t, IDX_REG_SRC,                      0);
    set_cost (t, IDX_REG_DST,                     37);
    set_cost (t, IDX_MEM_REG,                      6);
    set_cost (t, IDX_MEM_PLUS_REG_DISP,            1);
    set_cost (t, IDX_MEM_PLUS_REG_REG,            16);
    set_cost (t, IDX_MEM_OTHER,                    0);
    set_cost (t, IDX_CONST_INT_Q,                  0);
    set_cost (t, IDX_CONST_INT_W,                 39);
    set_cost (t, IDX_CONST_INT_L_1,               22);
    set_cost (t, IDX_CONST_INT_L_2,                2);
    set_cost (t, IDX_SYMBOL,                      36);
    set_cost (t, IDX_PLUS_REG_REG,                16);
    set_cost (t, IDX_PLUS_REG_CONSTQ,              8);
    set_cost (t, IDX_PLUS_REG_CONSTW,             34);
    set_cost (t, IDX_PLUS_REG_CONSTL,              7);
    set_cost (t, IDX_PLUS_OTHER,                  18);
    set_cost (t, IDX_LOGIC_REG_CONST,             40);
    set_cost (t, IDX_SHIFT_CONST,                  2);
    set_cost (t, IDX_SHIFT_CONST_W,                8);
    set_cost (t, IDX_CALL_OTHER,                  25);
    set_cost (t, IDX_DIV_L,                       10);
    set_cost (t, IDX_DIV_W,                       38);
    set_cost (t, IDX_LSL_SHIFT,                    8);
    set_cost (t, IDX_LSL_SHIFT_STEP,               1);
    set_cost (t, IDX_MEM_LONG_EXTRA,               0);
    set_cost (t, IDX_MEM_PREDEC_EXTRA,            11);
    set_cost (t, IDX_CLR_LONG_PENALTY,            26);
    set_cost (t, IDX_CLR_WORD_PENALTY,            10);
    set_cost (t, IDX_PLUS_LEA_OFFSET,             14);
    set_cost (t, IDX_PLUS_LONG_EXTRA,              1);
    set_cost (t, IDX_PLUS_SHORT_EXTRA,             1);
    set_cost (t, IDX_LOGIC_LONG_EXTRA,            17);
    set_cost (t, IDX_LOGIC_WORD_EXTRA,            12);
    set_cost (t, IDX_MULT_68000_BASE,              1);
    set_cost (t, IDX_MULT_68000_BITS,             28);
    set_cost (t, IDX_MULT_68000_TRANS,             9);
    set_cost (t, IDX_MULT_68000_WORD_BASE,        34);
    set_cost (t, IDX_MULT_68000_LONG_MUL,         40);
    set_cost (t, IDX_MULT_68000_WORD_MUL,         34);
    set_cost (t, IDX_EXTEND_EXTRA,                10);
}

/* ============================================
   68000/010 - SIZE
   SBF baseline, CMA-ES tuned
   (mul/div/shift zeroed: -Os cares about instruction
    count, not cycles; zero them to prefer the
    single-instruction form over shift/add chains)
   ============================================ */
static void
init_cost_size_68000 (int t[IDX_COUNT])
{
    for (int i = 0; i < IDX_COUNT; ++i) t[i] = 0;

    set_cost (t, IDX_REG_SRC,                      0);
    set_cost (t, IDX_REG_DST,                     37);
    set_cost (t, IDX_MEM_REG,                      6);
    set_cost (t, IDX_MEM_PLUS_REG_DISP,            1);
    set_cost (t, IDX_MEM_PLUS_REG_REG,            16);
    set_cost (t, IDX_MEM_OTHER,                    0);
    set_cost (t, IDX_CONST_INT_Q,                  0);
    set_cost (t, IDX_CONST_INT_W,                 39);
    set_cost (t, IDX_CONST_INT_L_1,               22);
    set_cost (t, IDX_CONST_INT_L_2,                2);
    set_cost (t, IDX_SYMBOL,                      36);
    set_cost (t, IDX_PLUS_REG_REG,                16);
    set_cost (t, IDX_PLUS_REG_CONSTQ,              8);
    set_cost (t, IDX_PLUS_REG_CONSTW,             34);
    set_cost (t, IDX_PLUS_REG_CONSTL,              7);
    set_cost (t, IDX_PLUS_OTHER,                  18);
    set_cost (t, IDX_LOGIC_REG_CONST,             40);
    set_cost (t, IDX_SHIFT_CONST,                  0);  /* zeroed for -Os */
    set_cost (t, IDX_SHIFT_CONST_W,                0);  /* zeroed for -Os */
    set_cost (t, IDX_CALL_OTHER,                  25);
    set_cost (t, IDX_DIV_L,                        0);  /* zeroed for -Os */
    set_cost (t, IDX_DIV_W,                        0);  /* zeroed for -Os */
    set_cost (t, IDX_LSL_SHIFT,                    0);  /* zeroed for -Os */
    set_cost (t, IDX_LSL_SHIFT_STEP,               0);  /* zeroed for -Os */
    set_cost (t, IDX_MEM_LONG_EXTRA,               0);
    set_cost (t, IDX_MEM_PREDEC_EXTRA,            11);
    set_cost (t, IDX_CLR_LONG_PENALTY,            26);
    set_cost (t, IDX_CLR_WORD_PENALTY,            10);
    set_cost (t, IDX_PLUS_LEA_OFFSET,             14);
    set_cost (t, IDX_PLUS_LONG_EXTRA,              1);
    set_cost (t, IDX_PLUS_SHORT_EXTRA,             1);
    set_cost (t, IDX_LOGIC_LONG_EXTRA,            17);
    set_cost (t, IDX_LOGIC_WORD_EXTRA,            12);
    set_cost (t, IDX_MULT_68000_BASE,              0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_BITS,              0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_TRANS,             0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_WORD_BASE,         0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_LONG_MUL,          0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_WORD_MUL,          0);  /* zeroed for -Os */
    set_cost (t, IDX_EXTEND_EXTRA,                10);
}

/* ============================================
   68020 - SPEED
   CMA-ES tuned
   ============================================ */
static void
init_cost_speed_68020 (int t[IDX_COUNT])
{
    for (int i = 0; i < IDX_COUNT; ++i) t[i] = 0;

    set_cost (t, IDX_REG_SRC,                      6);
    set_cost (t, IDX_REG_DST,                      6);
    set_cost (t, IDX_MEM_REG,                     22);
    set_cost (t, IDX_MEM_PLUS_REG_DISP,            7);
    set_cost (t, IDX_MEM_PLUS_REG_REG,            40);
    set_cost (t, IDX_MEM_OTHER,                    8);
    set_cost (t, IDX_CONST_INT_Q,                  5);
    set_cost (t, IDX_CONST_INT_W,                  6);
    set_cost (t, IDX_CONST_INT_L_1,               11);
    set_cost (t, IDX_CONST_INT_L_2,                6);
    set_cost (t, IDX_SYMBOL,                       4);
    set_cost (t, IDX_PLUS_REG_REG,                12);
    set_cost (t, IDX_PLUS_REG_CONSTQ,             16);
    set_cost (t, IDX_PLUS_REG_CONSTW,             38);
    set_cost (t, IDX_PLUS_REG_CONSTL,             39);
    set_cost (t, IDX_PLUS_OTHER,                  15);
    set_cost (t, IDX_LOGIC_REG_CONST,             30);
    set_cost (t, IDX_SHIFT_CONST,                 12);
    set_cost (t, IDX_SHIFT_CONST_W,                2);
    set_cost (t, IDX_CALL_OTHER,                  12);
    set_cost (t, IDX_DIV_L,                       40);
    set_cost (t, IDX_DIV_W,                       21);
    set_cost (t, IDX_LSL_SHIFT,                   10);
    set_cost (t, IDX_LSL_SHIFT_STEP,               0);
    set_cost (t, IDX_MEM_LONG_EXTRA,              16);
    set_cost (t, IDX_MEM_PREDEC_EXTRA,            15);
    set_cost (t, IDX_CLR_LONG_PENALTY,            32);
    set_cost (t, IDX_CLR_WORD_PENALTY,             3);
    set_cost (t, IDX_PLUS_LEA_OFFSET,             10);
    set_cost (t, IDX_PLUS_LONG_EXTRA,              0);
    set_cost (t, IDX_PLUS_SHORT_EXTRA,             5);
    set_cost (t, IDX_LOGIC_LONG_EXTRA,             4);
    set_cost (t, IDX_LOGIC_WORD_EXTRA,            12);
    set_cost (t, IDX_MULT_68000_BASE,              7);
    set_cost (t, IDX_MULT_68000_BITS,             34);
    set_cost (t, IDX_MULT_68000_TRANS,            15);
    set_cost (t, IDX_MULT_68000_WORD_BASE,        14);
    set_cost (t, IDX_MULT_68000_LONG_MUL,         35);
    set_cost (t, IDX_MULT_68000_WORD_MUL,         39);
    set_cost (t, IDX_EXTEND_EXTRA,                 2);
}

/* ============================================
   68020 - SIZE
   CMA-ES tuned
   (mul/div/shift zeroed: -Os cares about instruction
    count, not cycles; zero them to prefer the
    single-instruction form over shift/add chains)
   ============================================ */
static void
init_cost_size_68020 (int t[IDX_COUNT])
{
    for (int i = 0; i < IDX_COUNT; ++i) t[i] = 0;

    set_cost (t, IDX_REG_SRC,                      6);
    set_cost (t, IDX_REG_DST,                      6);
    set_cost (t, IDX_MEM_REG,                     22);
    set_cost (t, IDX_MEM_PLUS_REG_DISP,            7);
    set_cost (t, IDX_MEM_PLUS_REG_REG,            40);
    set_cost (t, IDX_MEM_OTHER,                    8);
    set_cost (t, IDX_CONST_INT_Q,                  5);
    set_cost (t, IDX_CONST_INT_W,                  6);
    set_cost (t, IDX_CONST_INT_L_1,               11);
    set_cost (t, IDX_CONST_INT_L_2,                6);
    set_cost (t, IDX_SYMBOL,                       4);
    set_cost (t, IDX_PLUS_REG_REG,                12);
    set_cost (t, IDX_PLUS_REG_CONSTQ,             16);
    set_cost (t, IDX_PLUS_REG_CONSTW,             38);
    set_cost (t, IDX_PLUS_REG_CONSTL,             39);
    set_cost (t, IDX_PLUS_OTHER,                  15);
    set_cost (t, IDX_LOGIC_REG_CONST,             30);
    set_cost (t, IDX_SHIFT_CONST,                  0);  /* zeroed for -Os */
    set_cost (t, IDX_SHIFT_CONST_W,                0);  /* zeroed for -Os */
    set_cost (t, IDX_CALL_OTHER,                  12);
    set_cost (t, IDX_DIV_L,                        0);  /* zeroed for -Os */
    set_cost (t, IDX_DIV_W,                        0);  /* zeroed for -Os */
    set_cost (t, IDX_LSL_SHIFT,                    0);  /* zeroed for -Os */
    set_cost (t, IDX_LSL_SHIFT_STEP,               0);  /* zeroed for -Os */
    set_cost (t, IDX_MEM_LONG_EXTRA,              16);
    set_cost (t, IDX_MEM_PREDEC_EXTRA,            15);
    set_cost (t, IDX_CLR_LONG_PENALTY,            32);
    set_cost (t, IDX_CLR_WORD_PENALTY,             3);
    set_cost (t, IDX_PLUS_LEA_OFFSET,             10);
    set_cost (t, IDX_PLUS_LONG_EXTRA,              0);
    set_cost (t, IDX_PLUS_SHORT_EXTRA,             5);
    set_cost (t, IDX_LOGIC_LONG_EXTRA,             4);
    set_cost (t, IDX_LOGIC_WORD_EXTRA,            12);
    set_cost (t, IDX_MULT_68000_BASE,              0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_BITS,              0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_TRANS,             0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_WORD_BASE,         0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_LONG_MUL,          0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_WORD_MUL,          0);  /* zeroed for -Os */
    set_cost (t, IDX_EXTEND_EXTRA,                 2);
}

/* ============================================
   68030 - SPEED
   real A3000 hardware, CMA-ES tuned
   ============================================ */
static void
init_cost_speed_68030 (int t[IDX_COUNT])
{
    for (int i = 0; i < IDX_COUNT; ++i) t[i] = 0;

    set_cost (t, IDX_REG_SRC,                      9);
    set_cost (t, IDX_REG_DST,                      1);
    set_cost (t, IDX_MEM_REG,                      7);
    set_cost (t, IDX_MEM_PLUS_REG_DISP,           19);
    set_cost (t, IDX_MEM_PLUS_REG_REG,            34);
    set_cost (t, IDX_MEM_OTHER,                    0);
    set_cost (t, IDX_CONST_INT_Q,                  6);
    set_cost (t, IDX_CONST_INT_W,                  9);
    set_cost (t, IDX_CONST_INT_L_1,               12);
    set_cost (t, IDX_CONST_INT_L_2,               10);
    set_cost (t, IDX_SYMBOL,                      17);
    set_cost (t, IDX_PLUS_REG_REG,                13);
    set_cost (t, IDX_PLUS_REG_CONSTQ,              6);
    set_cost (t, IDX_PLUS_REG_CONSTW,             40);
    set_cost (t, IDX_PLUS_REG_CONSTL,             25);
    set_cost (t, IDX_PLUS_OTHER,                  31);
    set_cost (t, IDX_LOGIC_REG_CONST,             16);
    set_cost (t, IDX_SHIFT_CONST,                  3);
    set_cost (t, IDX_SHIFT_CONST_W,               12);
    set_cost (t, IDX_CALL_OTHER,                  14);
    set_cost (t, IDX_DIV_L,                       40);
    set_cost (t, IDX_DIV_W,                       15);
    set_cost (t, IDX_LSL_SHIFT,                    5);
    set_cost (t, IDX_LSL_SHIFT_STEP,               1);
    set_cost (t, IDX_MEM_LONG_EXTRA,              19);
    set_cost (t, IDX_MEM_PREDEC_EXTRA,             4);
    set_cost (t, IDX_CLR_LONG_PENALTY,            40);
    set_cost (t, IDX_CLR_WORD_PENALTY,            14);
    set_cost (t, IDX_PLUS_LEA_OFFSET,             15);
    set_cost (t, IDX_PLUS_LONG_EXTRA,              4);
    set_cost (t, IDX_PLUS_SHORT_EXTRA,             2);
    set_cost (t, IDX_LOGIC_LONG_EXTRA,            17);
    set_cost (t, IDX_LOGIC_WORD_EXTRA,            21);
    set_cost (t, IDX_MULT_68000_BASE,             22);
    set_cost (t, IDX_MULT_68000_BITS,             29);
    set_cost (t, IDX_MULT_68000_TRANS,            26);
    set_cost (t, IDX_MULT_68000_WORD_BASE,        22);
    set_cost (t, IDX_MULT_68000_LONG_MUL,         38);
    set_cost (t, IDX_MULT_68000_WORD_MUL,         40);
    set_cost (t, IDX_EXTEND_EXTRA,                 7);
}

/* ============================================
   68030 - SIZE
   real A3000 hardware, CMA-ES tuned
   (mul/div/shift zeroed: -Os cares about instruction
    count, not cycles; zero them to prefer the
    single-instruction form over shift/add chains)
   ============================================ */
static void
init_cost_size_68030 (int t[IDX_COUNT])
{
    for (int i = 0; i < IDX_COUNT; ++i) t[i] = 0;

    set_cost (t, IDX_REG_SRC,                      9);
    set_cost (t, IDX_REG_DST,                      1);
    set_cost (t, IDX_MEM_REG,                      7);
    set_cost (t, IDX_MEM_PLUS_REG_DISP,           19);
    set_cost (t, IDX_MEM_PLUS_REG_REG,            34);
    set_cost (t, IDX_MEM_OTHER,                    0);
    set_cost (t, IDX_CONST_INT_Q,                  6);
    set_cost (t, IDX_CONST_INT_W,                  9);
    set_cost (t, IDX_CONST_INT_L_1,               12);
    set_cost (t, IDX_CONST_INT_L_2,               10);
    set_cost (t, IDX_SYMBOL,                      17);
    set_cost (t, IDX_PLUS_REG_REG,                13);
    set_cost (t, IDX_PLUS_REG_CONSTQ,              6);
    set_cost (t, IDX_PLUS_REG_CONSTW,             40);
    set_cost (t, IDX_PLUS_REG_CONSTL,             25);
    set_cost (t, IDX_PLUS_OTHER,                  31);
    set_cost (t, IDX_LOGIC_REG_CONST,             16);
    set_cost (t, IDX_SHIFT_CONST,                  0);  /* zeroed for -Os */
    set_cost (t, IDX_SHIFT_CONST_W,                0);  /* zeroed for -Os */
    set_cost (t, IDX_CALL_OTHER,                  14);
    set_cost (t, IDX_DIV_L,                        0);  /* zeroed for -Os */
    set_cost (t, IDX_DIV_W,                        0);  /* zeroed for -Os */
    set_cost (t, IDX_LSL_SHIFT,                    0);  /* zeroed for -Os */
    set_cost (t, IDX_LSL_SHIFT_STEP,               0);  /* zeroed for -Os */
    set_cost (t, IDX_MEM_LONG_EXTRA,              19);
    set_cost (t, IDX_MEM_PREDEC_EXTRA,             4);
    set_cost (t, IDX_CLR_LONG_PENALTY,            40);
    set_cost (t, IDX_CLR_WORD_PENALTY,            14);
    set_cost (t, IDX_PLUS_LEA_OFFSET,             15);
    set_cost (t, IDX_PLUS_LONG_EXTRA,              4);
    set_cost (t, IDX_PLUS_SHORT_EXTRA,             2);
    set_cost (t, IDX_LOGIC_LONG_EXTRA,            17);
    set_cost (t, IDX_LOGIC_WORD_EXTRA,            21);
    set_cost (t, IDX_MULT_68000_BASE,              0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_BITS,              0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_TRANS,             0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_WORD_BASE,         0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_LONG_MUL,          0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_WORD_MUL,          0);  /* zeroed for -Os */
    set_cost (t, IDX_EXTEND_EXTRA,                 7);
}

/* ============================================
   68040 - SPEED
   CMA-ES tuned
   ============================================ */
static void
init_cost_speed_68040 (int t[IDX_COUNT])
{
    for (int i = 0; i < IDX_COUNT; ++i) t[i] = 0;

    set_cost (t, IDX_REG_SRC,                      2);
    set_cost (t, IDX_REG_DST,                      1);
    set_cost (t, IDX_MEM_REG,                      9);
    set_cost (t, IDX_MEM_PLUS_REG_DISP,            1);
    set_cost (t, IDX_MEM_PLUS_REG_REG,            21);
    set_cost (t, IDX_MEM_OTHER,                   22);
    set_cost (t, IDX_CONST_INT_Q,                  0);
    set_cost (t, IDX_CONST_INT_W,                 25);
    set_cost (t, IDX_CONST_INT_L_1,               12);
    set_cost (t, IDX_CONST_INT_L_2,               38);
    set_cost (t, IDX_SYMBOL,                       4);
    set_cost (t, IDX_PLUS_REG_REG,                 9);
    set_cost (t, IDX_PLUS_REG_CONSTQ,              7);
    set_cost (t, IDX_PLUS_REG_CONSTW,             17);
    set_cost (t, IDX_PLUS_REG_CONSTL,              7);
    set_cost (t, IDX_PLUS_OTHER,                   9);
    set_cost (t, IDX_LOGIC_REG_CONST,              4);
    set_cost (t, IDX_SHIFT_CONST,                  9);
    set_cost (t, IDX_SHIFT_CONST_W,               24);
    set_cost (t, IDX_CALL_OTHER,                  36);
    set_cost (t, IDX_DIV_L,                       17);
    set_cost (t, IDX_DIV_W,                        7);
    set_cost (t, IDX_LSL_SHIFT,                   13);
    set_cost (t, IDX_LSL_SHIFT_STEP,               2);
    set_cost (t, IDX_MEM_LONG_EXTRA,               6);
    set_cost (t, IDX_MEM_PREDEC_EXTRA,            15);
    set_cost (t, IDX_CLR_LONG_PENALTY,            23);
    set_cost (t, IDX_CLR_WORD_PENALTY,             4);
    set_cost (t, IDX_PLUS_LEA_OFFSET,              8);
    set_cost (t, IDX_PLUS_LONG_EXTRA,              2);
    set_cost (t, IDX_PLUS_SHORT_EXTRA,            13);
    set_cost (t, IDX_LOGIC_LONG_EXTRA,             3);
    set_cost (t, IDX_LOGIC_WORD_EXTRA,             9);
    set_cost (t, IDX_MULT_68000_BASE,             24);
    set_cost (t, IDX_MULT_68000_BITS,             11);
    set_cost (t, IDX_MULT_68000_TRANS,             1);
    set_cost (t, IDX_MULT_68000_WORD_BASE,        24);
    set_cost (t, IDX_MULT_68000_LONG_MUL,         40);
    set_cost (t, IDX_MULT_68000_WORD_MUL,         40);
    set_cost (t, IDX_EXTEND_EXTRA,                38);
}

/* ============================================
   68040 - SIZE
   CMA-ES tuned
   (mul/div/shift zeroed: -Os cares about instruction
    count, not cycles; zero them to prefer the
    single-instruction form over shift/add chains)
   ============================================ */
static void
init_cost_size_68040 (int t[IDX_COUNT])
{
    for (int i = 0; i < IDX_COUNT; ++i) t[i] = 0;

    set_cost (t, IDX_REG_SRC,                      2);
    set_cost (t, IDX_REG_DST,                      1);
    set_cost (t, IDX_MEM_REG,                      9);
    set_cost (t, IDX_MEM_PLUS_REG_DISP,            1);
    set_cost (t, IDX_MEM_PLUS_REG_REG,            21);
    set_cost (t, IDX_MEM_OTHER,                   22);
    set_cost (t, IDX_CONST_INT_Q,                  0);
    set_cost (t, IDX_CONST_INT_W,                 25);
    set_cost (t, IDX_CONST_INT_L_1,               12);
    set_cost (t, IDX_CONST_INT_L_2,               38);
    set_cost (t, IDX_SYMBOL,                       4);
    set_cost (t, IDX_PLUS_REG_REG,                 9);
    set_cost (t, IDX_PLUS_REG_CONSTQ,              7);
    set_cost (t, IDX_PLUS_REG_CONSTW,             17);
    set_cost (t, IDX_PLUS_REG_CONSTL,              7);
    set_cost (t, IDX_PLUS_OTHER,                   9);
    set_cost (t, IDX_LOGIC_REG_CONST,              4);
    set_cost (t, IDX_SHIFT_CONST,                  0);  /* zeroed for -Os */
    set_cost (t, IDX_SHIFT_CONST_W,                0);  /* zeroed for -Os */
    set_cost (t, IDX_CALL_OTHER,                  36);
    set_cost (t, IDX_DIV_L,                        0);  /* zeroed for -Os */
    set_cost (t, IDX_DIV_W,                        0);  /* zeroed for -Os */
    set_cost (t, IDX_LSL_SHIFT,                    0);  /* zeroed for -Os */
    set_cost (t, IDX_LSL_SHIFT_STEP,               0);  /* zeroed for -Os */
    set_cost (t, IDX_MEM_LONG_EXTRA,               6);
    set_cost (t, IDX_MEM_PREDEC_EXTRA,            15);
    set_cost (t, IDX_CLR_LONG_PENALTY,            23);
    set_cost (t, IDX_CLR_WORD_PENALTY,             4);
    set_cost (t, IDX_PLUS_LEA_OFFSET,              8);
    set_cost (t, IDX_PLUS_LONG_EXTRA,              2);
    set_cost (t, IDX_PLUS_SHORT_EXTRA,            13);
    set_cost (t, IDX_LOGIC_LONG_EXTRA,             3);
    set_cost (t, IDX_LOGIC_WORD_EXTRA,             9);
    set_cost (t, IDX_MULT_68000_BASE,              0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_BITS,              0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_TRANS,             0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_WORD_BASE,         0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_LONG_MUL,          0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_WORD_MUL,          0);  /* zeroed for -Os */
    set_cost (t, IDX_EXTEND_EXTRA,                38);
}

/* ============================================
   68060 - SPEED
   CMA-ES tuned
   ============================================ */
static void
init_cost_speed_68060 (int t[IDX_COUNT])
{
    for (int i = 0; i < IDX_COUNT; ++i) t[i] = 0;

    set_cost (t, IDX_REG_SRC,                     19);
    set_cost (t, IDX_REG_DST,                     20);
    set_cost (t, IDX_MEM_REG,                     21);
    set_cost (t, IDX_MEM_PLUS_REG_DISP,            5);
    set_cost (t, IDX_MEM_PLUS_REG_REG,            30);
    set_cost (t, IDX_MEM_OTHER,                    0);
    set_cost (t, IDX_CONST_INT_Q,                  3);
    set_cost (t, IDX_CONST_INT_W,                  4);
    set_cost (t, IDX_CONST_INT_L_1,                0);
    set_cost (t, IDX_CONST_INT_L_2,               33);
    set_cost (t, IDX_SYMBOL,                       5);
    set_cost (t, IDX_PLUS_REG_REG,                23);
    set_cost (t, IDX_PLUS_REG_CONSTQ,              4);
    set_cost (t, IDX_PLUS_REG_CONSTW,              7);
    set_cost (t, IDX_PLUS_REG_CONSTL,             12);
    set_cost (t, IDX_PLUS_OTHER,                  17);
    set_cost (t, IDX_LOGIC_REG_CONST,              5);
    set_cost (t, IDX_SHIFT_CONST,                 12);
    set_cost (t, IDX_SHIFT_CONST_W,               25);
    set_cost (t, IDX_CALL_OTHER,                  37);
    set_cost (t, IDX_DIV_L,                       18);
    set_cost (t, IDX_DIV_W,                       16);
    set_cost (t, IDX_LSL_SHIFT,                   13);
    set_cost (t, IDX_LSL_SHIFT_STEP,               5);
    set_cost (t, IDX_MEM_LONG_EXTRA,               0);
    set_cost (t, IDX_MEM_PREDEC_EXTRA,            20);
    set_cost (t, IDX_CLR_LONG_PENALTY,             1);
    set_cost (t, IDX_CLR_WORD_PENALTY,            15);
    set_cost (t, IDX_PLUS_LEA_OFFSET,              7);
    set_cost (t, IDX_PLUS_LONG_EXTRA,              4);
    set_cost (t, IDX_PLUS_SHORT_EXTRA,            15);
    set_cost (t, IDX_LOGIC_LONG_EXTRA,            28);
    set_cost (t, IDX_LOGIC_WORD_EXTRA,            32);
    set_cost (t, IDX_MULT_68000_BASE,             30);
    set_cost (t, IDX_MULT_68000_BITS,             40);
    set_cost (t, IDX_MULT_68000_TRANS,            20);
    set_cost (t, IDX_MULT_68000_WORD_BASE,         5);
    set_cost (t, IDX_MULT_68000_LONG_MUL,         39);
    set_cost (t, IDX_MULT_68000_WORD_MUL,         32);
    set_cost (t, IDX_EXTEND_EXTRA,                40);
}

/* ============================================
   68060 - SIZE
   CMA-ES tuned
   (mul/div/shift zeroed: -Os cares about instruction
    count, not cycles; zero them to prefer the
    single-instruction form over shift/add chains)
   ============================================ */
static void
init_cost_size_68060 (int t[IDX_COUNT])
{
    for (int i = 0; i < IDX_COUNT; ++i) t[i] = 0;

    set_cost (t, IDX_REG_SRC,                     19);
    set_cost (t, IDX_REG_DST,                     20);
    set_cost (t, IDX_MEM_REG,                     21);
    set_cost (t, IDX_MEM_PLUS_REG_DISP,            5);
    set_cost (t, IDX_MEM_PLUS_REG_REG,            30);
    set_cost (t, IDX_MEM_OTHER,                    0);
    set_cost (t, IDX_CONST_INT_Q,                  3);
    set_cost (t, IDX_CONST_INT_W,                  4);
    set_cost (t, IDX_CONST_INT_L_1,                0);
    set_cost (t, IDX_CONST_INT_L_2,               33);
    set_cost (t, IDX_SYMBOL,                       5);
    set_cost (t, IDX_PLUS_REG_REG,                23);
    set_cost (t, IDX_PLUS_REG_CONSTQ,              4);
    set_cost (t, IDX_PLUS_REG_CONSTW,              7);
    set_cost (t, IDX_PLUS_REG_CONSTL,             12);
    set_cost (t, IDX_PLUS_OTHER,                  17);
    set_cost (t, IDX_LOGIC_REG_CONST,              5);
    set_cost (t, IDX_SHIFT_CONST,                  0);  /* zeroed for -Os */
    set_cost (t, IDX_SHIFT_CONST_W,                0);  /* zeroed for -Os */
    set_cost (t, IDX_CALL_OTHER,                  37);
    set_cost (t, IDX_DIV_L,                        0);  /* zeroed for -Os */
    set_cost (t, IDX_DIV_W,                        0);  /* zeroed for -Os */
    set_cost (t, IDX_LSL_SHIFT,                    0);  /* zeroed for -Os */
    set_cost (t, IDX_LSL_SHIFT_STEP,               0);  /* zeroed for -Os */
    set_cost (t, IDX_MEM_LONG_EXTRA,               0);
    set_cost (t, IDX_MEM_PREDEC_EXTRA,            20);
    set_cost (t, IDX_CLR_LONG_PENALTY,             1);
    set_cost (t, IDX_CLR_WORD_PENALTY,            15);
    set_cost (t, IDX_PLUS_LEA_OFFSET,              7);
    set_cost (t, IDX_PLUS_LONG_EXTRA,              4);
    set_cost (t, IDX_PLUS_SHORT_EXTRA,            15);
    set_cost (t, IDX_LOGIC_LONG_EXTRA,            28);
    set_cost (t, IDX_LOGIC_WORD_EXTRA,            32);
    set_cost (t, IDX_MULT_68000_BASE,              0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_BITS,              0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_TRANS,             0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_WORD_BASE,         0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_LONG_MUL,          0);  /* zeroed for -Os */
    set_cost (t, IDX_MULT_68000_WORD_MUL,          0);  /* zeroed for -Os */
    set_cost (t, IDX_EXTEND_EXTRA,                40);
}

/* ============================================
   Cost map for M68K_COSTS_FILE overrides (tuning only)
   ============================================ */
#if M68K_SWITCHES_MODE
struct cost_map_entry { const char *name; int index; };
static const struct cost_map_entry cost_map[] = {
    { "cost_reg_src",           IDX_REG_SRC },
    { "cost_reg_dst",           IDX_REG_DST },
    { "cost_mem_reg",           IDX_MEM_REG },
    { "cost_mem_plus_reg_disp", IDX_MEM_PLUS_REG_DISP },
    { "cost_mem_plus_reg_reg",  IDX_MEM_PLUS_REG_REG },
    { "cost_mem_other",         IDX_MEM_OTHER },
    { "cost_const_int_q",       IDX_CONST_INT_Q },
    { "cost_const_int_w",       IDX_CONST_INT_W },
    { "cost_const_int_l_1",     IDX_CONST_INT_L_1 },
    { "cost_const_int_l_2",     IDX_CONST_INT_L_2 },
    { "cost_symbol",            IDX_SYMBOL },
    { "cost_plus_reg_reg",      IDX_PLUS_REG_REG },
    { "cost_plus_reg_constq",   IDX_PLUS_REG_CONSTQ },
    { "cost_plus_reg_constw",   IDX_PLUS_REG_CONSTW },
    { "cost_plus_reg_constl",   IDX_PLUS_REG_CONSTL },
    { "cost_plus_other",        IDX_PLUS_OTHER },
    { "cost_logic_reg_const",   IDX_LOGIC_REG_CONST },
    { "cost_shift_const",       IDX_SHIFT_CONST },
    { "cost_shift_const_w",     IDX_SHIFT_CONST_W },
    { "cost_branch",            IDX_BRANCH },
    { "cost_set_reg_reg",       IDX_SET_REG_REG },
    { "cost_call_other",        IDX_CALL_OTHER },
    { "cost_div_l",             IDX_DIV_L },
    { "cost_div_w",             IDX_DIV_W },
    { "cost_add_l",             IDX_ADD_L },
    { "cost_sub_l",             IDX_SUB_L },
    { "cost_moveq",             IDX_MOVEQ },
    { "cost_lsl_shift",         IDX_LSL_SHIFT },
    { "cost_lsl_shift_step",    IDX_LSL_SHIFT_STEP },

    { "cost_mem_long_extra",    IDX_MEM_LONG_EXTRA },
    { "cost_mem_predec_extra",  IDX_MEM_PREDEC_EXTRA },
    { "cost_clr_long_penalty",  IDX_CLR_LONG_PENALTY },
    { "cost_clr_word_penalty",  IDX_CLR_WORD_PENALTY },
    { "cost_plus_lea_offset",   IDX_PLUS_LEA_OFFSET },
    { "cost_plus_long_extra",   IDX_PLUS_LONG_EXTRA },
    { "cost_plus_short_extra",  IDX_PLUS_SHORT_EXTRA },
    { "cost_logic_long_extra",  IDX_LOGIC_LONG_EXTRA },
    { "cost_logic_word_extra",  IDX_LOGIC_WORD_EXTRA },
    { "cost_mult_68000_base",   IDX_MULT_68000_BASE },
    { "cost_mult_68000_bits",   IDX_MULT_68000_BITS },
    { "cost_mult_68000_trans",  IDX_MULT_68000_TRANS },
    { "cost_mult_68000_word_base", IDX_MULT_68000_WORD_BASE },
    { "cost_mult_68000_long_mul",  IDX_MULT_68000_LONG_MUL },
    { "cost_mult_68000_word_mul",  IDX_MULT_68000_WORD_MUL },
    { "cost_extend_extra",      IDX_EXTEND_EXTRA },
};
#endif

static int *active_speed;
static int *active_size;

/* Cost-table selection by m68k_tune value.

   For the 680x0, m68k_tune is one of: u68000, u68010, u68020, u68030,
   u68040, u68060, u68020_40, u68020_60.

   The tables are grouped by architectural family:

     68000, 68010   -> 68000_10   (distinct: 2-cycle shifts, emulated
                                   mul/div, no cache)
     68020          -> 68020
     68030          -> 68030      (real A3000 hardware, not Volamos)
     68040          -> 68040
     68060          -> 68060      (superscalar, deeper pipeline)
     u68020_40      -> 68020      (the code must run well on a 68020)
     u68020_60      -> 68060      (tune for 68060; the target is the 68060)

   There is no u68080: nothing sets m68k_tune for the 68080 (Apollo).
*/

static void
m68k_select_cost_tables (void)
{
    if (m68k_tune == u68000 || m68k_tune == u68010)
      {
        init_cost_speed_68000 (cost_speed_68000_10);
        init_cost_size_68000  (cost_size_68000_10);
        active_speed = cost_speed_68000_10;
        active_size  = cost_size_68000_10;
      }
    else if (m68k_tune == u68020 || m68k_tune == u68020_40)
      {
        init_cost_speed_68020 (cost_speed_68020);
        init_cost_size_68020  (cost_size_68020);
        active_speed = cost_speed_68020;
        active_size  = cost_size_68020;
      }
    else if (m68k_tune == u68030)
      {
        init_cost_speed_68030 (cost_speed_68030);
        init_cost_size_68030  (cost_size_68030);
        active_speed = cost_speed_68030;
        active_size  = cost_size_68030;
      }
    else if (m68k_tune == u68040)
      {
        init_cost_speed_68040 (cost_speed_68040);
        init_cost_size_68040  (cost_size_68040);
        active_speed = cost_speed_68040;
        active_size  = cost_size_68040;
      }
    else if (m68k_tune == u68060 || m68k_tune == u68020_60)
      {
        init_cost_speed_68060 (cost_speed_68060);
        init_cost_size_68060  (cost_size_68060);
        active_speed = cost_speed_68060;
        active_size  = cost_size_68060;
      }
    else
      {
        /* CPU32 and ColdFire, which have no tables of their own.  */
        init_cost_speed_68030 (cost_speed_68030);
        init_cost_size_68030  (cost_size_68030);
        active_speed = cost_speed_68030;
        active_size  = cost_size_68030;
      }
}

#if M68K_SWITCHES_MODE
/* Override loader - for tuning and diagnostics only. Not a supported
   user-facing feature; the .txt format is not stable across releases. */
static void
load_cost_overrides (const char *filename, int table[])
{
    FILE *f = fopen (filename, "r");
    if (!f) return;

    char line[256];
    int  lineno = 0;

    while (fgets (line, sizeof (line), f))
      {
        char *p = line;
        lineno++;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == '\n' || *p == '\r' || *p == 0) continue;

        char name[128];
        int  value;
        if (sscanf (p, " %127[^= \t] = %d", name, &value) != 2) {
            fprintf (stderr, "%s:%d: syntax error: %s", filename, lineno, line);
            continue;
        }

        for (char *q = name; *q; q++) if (*q >= 'A' && *q <= 'Z') *q += 0x20;

        int found = 0;
        for (size_t i = 0; i < sizeof (cost_map) / sizeof (cost_map[0]); i++) {
            if (strcmp (cost_map[i].name, name) == 0) {
                table[cost_map[i].index] = value;
                found = 1;
                break;
            }
        }
        if (!found) fprintf (stderr, "%s:%d: unknown cost name '%s'\n", filename, lineno, name);
      }
    fclose (f);
}
#endif

static void
m68k_init_costs (bool speed ATTRIBUTE_UNUSED)
{
    m68k_select_cost_tables ();

#if M68K_SWITCHES_MODE
    /* Opt-in override for tuning: M68K_COSTS_FILE points to a text file
       of "name = value" pairs. No fallback filenames. Not in a release
       compiler, which reads no file or environment variable that could
       change the code it generates. */
    const char *env = getenv ("M68K_COSTS_FILE");
    if (env && *env)
      {
        load_cost_overrides (env, active_speed);
        load_cost_overrides (env, active_size);
      }
#endif
}

#define COST_TABLE  (speed ? active_speed : active_size)
#define COST_IS_UNDEFINED(idx)  (COST_TABLE[idx] < 0)

#define COST_CONST_INT_W        (COST_TABLE[IDX_CONST_INT_W])
#define COST_CONST_INT_L_1      (COST_TABLE[IDX_CONST_INT_L_1])
#define COST_CONST_INT_L_2      (COST_TABLE[IDX_CONST_INT_L_2])
#define COST_SYMBOL             (COST_TABLE[IDX_SYMBOL])
#define COST_PLUS_REG_REG       (COST_TABLE[IDX_PLUS_REG_REG])
#define COST_PLUS_REG_CONSTQ    (COST_TABLE[IDX_PLUS_REG_CONSTQ])
#define COST_PLUS_REG_CONSTW    (COST_TABLE[IDX_PLUS_REG_CONSTW])
#define COST_PLUS_REG_CONSTL    (COST_TABLE[IDX_PLUS_REG_CONSTL])
#define COST_PLUS_OTHER         (COST_TABLE[IDX_PLUS_OTHER])
#define COST_LOGIC_REG_CONST    (COST_TABLE[IDX_LOGIC_REG_CONST])
#define COST_SHIFT_CONST        (COST_TABLE[IDX_SHIFT_CONST])
#define COST_SHIFT_CONST_W      (COST_TABLE[IDX_SHIFT_CONST_W])
#define COST_BRANCH             (COST_TABLE[IDX_BRANCH])
#define COST_SET_REG_REG        (COST_TABLE[IDX_SET_REG_REG])
#define COST_CALL_OTHER         (COST_TABLE[IDX_CALL_OTHER])

/* Divide cost table holds divide-cost / 4; multiply by 4 to get
   the actual cost. This normalizes the range for CMA-ES (the raw
   divide costs are > 100, which is out of scale with the
   other entries). */
#define COST_DIV_L              (COST_TABLE[IDX_DIV_L]*4)
/* A 32-bit multiply or divide without the instruction for it: a jsr to
   __mulsi3, __udivsi3 or kin, and the two pushes of its arguments.  */
#define COST_LIBCALL            (COST_TABLE[IDX_CALL_OTHER] \
                                 + 2 * COST_TABLE[IDX_MEM_PREDEC_EXTRA])
#define COST_DIV_W              (COST_TABLE[IDX_DIV_W]*4)
#define COST_ADD_L              (COST_TABLE[IDX_ADD_L])
#define COST_SUB_L              (COST_TABLE[IDX_SUB_L])
#define COST_MOVEQ              (COST_TABLE[IDX_MOVEQ])
#define COST_LSL_SHIFT(shift)   (COST_TABLE[IDX_LSL_SHIFT] + (shift) * COST_TABLE[IDX_LSL_SHIFT_STEP])

static int
const_int_cost (HOST_WIDE_INT i)
{
  switch (m68k_const_method (i))
    {
    case MOVQ: return 0;
    case MVZ: case MVS: case NOTB: case NOTW: case NEGW: case SWAP: return 1;
    case MOVL: return 2;
    }
  return 0;
}


/* ============================================
   SBF Engine (Fully table-driven)
   ============================================ */
/* Return true if X is a 32 x 32 -> 64 multiply: both operands are the
   same extension of a 32-bit value, or the second is a constant that
   such an extension gives.  The 68020 to 68040 do it with one muls.l or
   mulu.l, the 68000, the 68010 and the 68060 with the sequence that the
   MULT cost counts.  A multiply by a full 64-bit value is not one.  */

static bool
m68k_widening_mult_p (const_rtx x)
{
  if (GET_CODE (x) != MULT || GET_MODE_SIZE (GET_MODE (x)) != 8)
    return false;
  rtx a = XEXP (x, 0);
  rtx b = XEXP (x, 1);
  enum rtx_code ext = GET_CODE (a);
  if ((ext != ZERO_EXTEND && ext != SIGN_EXTEND)
      || GET_MODE_SIZE (GET_MODE (XEXP (a, 0))) != 4)
    return false;
  if (CONST_INT_P (b))
    return (ext == SIGN_EXTEND
	    ? IN_RANGE (INTVAL (b), -HOST_WIDE_INT_C (0x80000000),
			HOST_WIDE_INT_C (0x7fffffff))
	    : IN_RANGE (INTVAL (b), 0, HOST_WIDE_INT_C (0xffffffff)));
  return (GET_CODE (b) == ext
	  && GET_MODE_SIZE (GET_MODE (XEXP (b, 0))) == 4);
}

/* Return true if X is the high half of a 32 x 32 -> 64 multiply, which
   a division by a constant uses.  The multiply puts it in a register of
   its own, so the shift is not an instruction.  */

static bool
m68k_widening_mult_high_p (const_rtx x)
{
  return ((GET_CODE (x) == LSHIFTRT || GET_CODE (x) == ASHIFTRT)
	  && CONST_INT_P (XEXP (x, 1))
	  && INTVAL (XEXP (x, 1)) * 2 == GET_MODE_BITSIZE (GET_MODE (x))
	  && m68k_widening_mult_p (XEXP (x, 0)));
}

/* Return true if X is a symbol, or a symbol plus a constant in a CONST.  */

static bool
m68k_symbol_plus_const_p (const_rtx x)
{
  if (GET_CODE (x) == CONST
      && GET_CODE (XEXP (x, 0)) == PLUS
      && CONST_INT_P (XEXP (XEXP (x, 0), 1)))
    x = XEXP (XEXP (x, 0), 0);
  return SYMBOL_REF_P (x);
}

   static bool
m68k_costs_engine (rtx x, machine_mode mode, int outer_code,
                            int opno, int *total, bool speed)
{
    int code = GET_CODE (x);
    int total2 = 0;

    switch (code)
      {
      case CALL:
        {
          if (COST_IS_UNDEFINED (IDX_CALL_OTHER)) return false;
          *total = COST_CALL_OTHER;
          return true;
        }
      case EQ: case NE: case GE: case GT: case GTU: case LE: case LT:
      case GEU: case LEU: case LTU:
        if (COST_IS_UNDEFINED (IDX_BRANCH)) return false;
        *total = COST_BRANCH;
        return true;
      case ZERO_EXTRACT:
        if (outer_code == COMPARE && GET_CODE (XEXP (x, 1)) == CONST_INT && INTVAL (XEXP (x, 1)) == 1) {
            *total = 2; return true;
        }
        /* FALLTHRU */
      case SIGN_EXTRACT:
        /* bfextu/bfexts on a register: no cheaper than the pair of shifts
           it stands for.  Unpriced, it costs no more than its operands, and
           combine turns a byte taken from a shift into a bitfield extract,
           which takes several times as long on the 68040.  */
        if (REG_P (XEXP (x, 0)) || SUBREG_P (XEXP (x, 0)))
          {
            *total = 2 * COST_SHIFT_CONST;
            return true;
          }
        return false;
      case POST_INC:
        *total = 0;
        return true;
      case TRUNCATE:
        /* Free on a register.  On anything else, such as the high part
           of a widening multiply, it costs what it truncates.  */
        if (REG_P (XEXP (x, 0)) || SUBREG_P (XEXP (x, 0))) {
            *total = 0;
            return true;
        }
        return m68k_costs_engine (XEXP (x, 0), GET_MODE (XEXP (x, 0)), code, opno, total, speed);
      case PRE_DEC:
        *total = 2;
        return true;
      case REG:
        if (opno) {
            if (COST_IS_UNDEFINED (IDX_REG_SRC)) return false;
            *total = COST_TABLE[IDX_REG_SRC];
        } else {
            if (COST_IS_UNDEFINED (IDX_REG_DST)) return false;
            *total = COST_TABLE[IDX_REG_DST];
        }
        return true;
      case SYMBOL_REF:
        if (COST_IS_UNDEFINED (IDX_SYMBOL)) return false;
        *total = COST_SYMBOL;
        return true;
      case IF_THEN_ELSE:
        *total = 10;
        return true;
      case SET:
        {
          rtx a = XEXP(x, 0);
          rtx b = XEXP(x, 1);
          if (m68k_costs_engine (a, mode, code, 0, total, speed)
              && m68k_costs_engine (b, mode, code, 1, &total2, speed))
            {
              *total += total2;
              if (MEM_P(a) && GET_CODE(b) == CONST_INT && INTVAL(b) == 0) {
                  *total += GET_MODE_SIZE(mode) > 2 ? COST_TABLE[IDX_CLR_LONG_PENALTY] : COST_TABLE[IDX_CLR_WORD_PENALTY];
                  if (GET_CODE(XEXP(a, 0)) == PRE_DEC) *total += 2;
              }
              return true;
            }
          break;
        }
      case CONST:
        {
          rtx a = XEXP(x, 0);
          if (GET_CODE(a) == PLUS && SYMBOL_REF_P(XEXP(a,0)) && GET_CODE(XEXP(a, 1)) == CONST_INT) {
              if (COST_IS_UNDEFINED (IDX_SYMBOL)) return false;
              *total = COST_SYMBOL;
              return true;
          }
          *total = 0;
          break;
        }
      case MULT:
        {
          rtx a = XEXP(x, 0);
          rtx b = XEXP(x, 1);

          if (GET_CODE(b) == CONST_INT)
            {
              unsigned HOST_WIDE_INT n = absu_hwi (INTVAL(b));
	      /* A negative power also needs a negation.  For counts above
		 eight, preserve the register-shift estimate on targets with
		 long multiply.  On 68000 and 68010 it hides a libcall.  */
	      if (pow2p_hwi (n)
		  && (INTVAL (b) > 0
		      || (exact_log2 (n) > 8
			  && (TARGET_68020 || TARGET_COLDFIRE))))
		{
		  int x_shift = exact_log2 (n);
		  *total = (GET_MODE_SIZE (mode) > 2
			    ? COST_SHIFT_CONST : COST_SHIFT_CONST_W);
		  *total += COST_TABLE[IDX_LSL_SHIFT_STEP] * x_shift;
		  return true;
		}
            }

          /* A 32 x 32 -> 64 multiply, the high part of which a division
             by a constant uses.  The 68000, the 68010 and the 68060 have no
             mulu.l with a 64-bit result: it takes four mulu.w and the adds
             between them.  */
          if ((GET_CODE (a) == ZERO_EXTEND || GET_CODE (a) == SIGN_EXTEND)
              && GET_MODE_SIZE (GET_MODE (XEXP (a, 0))) == 4) {
	      if (!speed && !(TARGET_68020 || TARGET_COLDFIRE))
		{
		  *total = COST_LIBCALL;
		  return true;
		}
              *total = (TUNE_68060 || !TARGET_68020)
                       ? 4 * COST_TABLE[IDX_MULT_68000_WORD_MUL] + COST_TABLE[IDX_ADD_L]
                       : COST_TABLE[IDX_MULT_68000_LONG_MUL];
              return true;
          }

          if (GET_CODE (a) == ZERO_EXTEND || GET_CODE (a) == SIGN_EXTEND) {
              *total = 0;
              mode = HImode;
          } else if (!m68k_costs_engine (a, mode, code, 0, total, speed)) {
              break;
          }

	  if (!speed && SCALAR_INT_MODE_P (mode) && GET_MODE_SIZE (mode) > 2
	      && !(TARGET_68020 || TARGET_COLDFIRE))
	    {
	      *total += COST_LIBCALL;
	      return true;
	    }

          if (speed) {
              int f = (GET_MODE_SIZE(mode) > 2) ? COST_TABLE[IDX_MULT_68000_LONG_MUL] : COST_TABLE[IDX_MULT_68000_WORD_MUL];
              if (GET_CODE(b) == CONST_INT && GET_MODE_SIZE(mode) == 2) {
                  unsigned HOST_WIDE_INT i = absu_hwi (INTVAL(b));
                  int bits = 0;
                  unsigned l = 0;
                  if (i > 0) {
                      if (GET_CODE (a) == ZERO_EXTEND) {
                          while (i) { ++bits; i>>=1; }
                      } else {
                          while (i || l) { if ((i&1) != l) { l = !l; ++bits; } i >>= 1; }
                      }
                      f = COST_TABLE[IDX_MULT_68000_WORD_BASE] + 2 * bits;
                  }
              }
              *total += f;
          } else {
              *total += GET_MODE_SIZE(mode) > 2 ? COST_TABLE[IDX_MULT_68000_LONG_MUL] : COST_TABLE[IDX_MULT_68000_WORD_MUL];
              /* The size tables have the multiply at 0: one instruction
                 is shorter than a chain of shifts and additions.  But
                 muls.l by a constant is 4 bytes and needs the constant in
                 a register, 6 bytes in all.  For a constant 2^k + 1 or
                 2^k - 1, as 3, 5, 7 or 9, the chain is one shift and one
                 addition or subtraction: no longer than that, and several
                 times as fast from the 68020 to the 68040.  The tables
                 have the shifts at 0 too, so only these constants are
                 priced above their chain; any other stays muls.l.  */
              if ((TARGET_68020 || TARGET_COLDFIRE)
                  && mode == SImode && CONST_INT_P (b))
                {
                  unsigned HOST_WIDE_INT n = absu_hwi (INTVAL (b));
                  if (n >= 3 && (pow2p_hwi (n - 1) || pow2p_hwi (n + 1)))
                    *total += 4 * COST_TABLE[IDX_PLUS_REG_REG];
                }
          }
	  /* A 68020/30 long multiply by a constant also needs the immediate
	     source or a register holding it.  Include that cost when
	     comparing with shifts and adds, as for multiplication by 52.  */
	  if (speed && (m68k_tune == u68020 || m68k_tune == u68020_40
			|| m68k_tune == u68030)
	      && mode == SImode
	      && CONST_INT_P (b))
	    {
	      if (!m68k_costs_engine (b, mode, code, 1, &total2, speed))
		return false;
	      *total += total2;
	    }
          return true;
        }
      case DIV:
      case UDIV:
      case MOD:
      case UMOD:
        {
          rtx a = XEXP(x, 0);
	  /* Without divs.l and divu.l, a 32-bit division is a call to
	     __udivsi3 or kin, whose fast path is two divu.w.  That is what
	     a division by a constant competes with.  */
	  bool libcall = (SCALAR_INT_MODE_P (mode)
			  && GET_MODE_SIZE (mode) > 2
			  && !(TARGET_68020 || TARGET_CF_HWDIV));
	  int libcall_cost = speed ? COST_LIBCALL + 2 * COST_DIV_W : COST_LIBCALL;
	  if (m68k_costs_engine (a, mode, code, 0, total, speed))
	    {
	      if (libcall)
		*total += libcall_cost;
	      else
		*total += GET_MODE_SIZE (mode) > 2 ? COST_DIV_L : COST_DIV_W;
	      /* The size tables have the divide at 0.  divs.l by a constant
		 is 4 bytes and needs the constant in a register: as long as
		 three additions, so not "cheap" for expand_divmod, which
		 asks for two.  A signed division by a power of two is then
		 the sign test, an addition and asr: 2 to 4 bytes more, and
		 about 80 cycles fewer on the 68020 and 68030.  */
	      if (!speed && !libcall && code == DIV
		  && mode == SImode && CONST_INT_P (XEXP (x, 1))
		  && pow2p_hwi (absu_hwi (INTVAL (XEXP (x, 1)))))
		*total += 3 * COST_TABLE[IDX_PLUS_REG_REG];
	      return true;
	    }
	  if (libcall)
	    {
	      *total = libcall_cost;
	      return true;
	    }
	  break;
        }
      case ASHIFT:
      case ASHIFTRT:
      case LSHIFTRT:
        {
          rtx a = XEXP(x, 0);
          rtx b = XEXP(x, 1);

          if (m68k_widening_mult_high_p (x))
            return m68k_costs_engine (a, mode, code, 0, total, speed);

          if (REG_P(a) || SUBREG_P(a)) {

              if (GET_CODE(b) == CONST_INT) {
                  int sv = INTVAL(b);
                  *total = (GET_MODE_SIZE(mode) > 2 ? COST_SHIFT_CONST : COST_SHIFT_CONST_W);

                  // non linear - based on swap
                  if (sv < 16) {
                      *total += COST_TABLE[IDX_LSL_SHIFT_STEP] * sv;
                  } else {
                      *total += COST_TABLE[IDX_LSL_SHIFT_STEP] * (4 + (sv - 16));
                  }
                  return true;
              }
              *total = (GET_MODE_SIZE(mode) > 2 ? COST_SHIFT_CONST : COST_SHIFT_CONST_W) ;
              if (speed) *total += 16;
              return true;
          }
          if (m68k_costs_engine (XEXP(x, 0), mode, code, 0, total, speed)) {
              *total += 8;
              return true;
          }
          break;
        }
      case SUBREG:
      case STRICT_LOW_PART:
        if (GET_CODE (XEXP(x, 0)) == SUBREG || GET_CODE (XEXP(x, 0)) == STRICT_LOW_PART) return false;
        return m68k_costs_engine (XEXP(x, 0), GET_MODE(XEXP(x, 0)), outer_code, opno, total, speed);
      case ZERO_EXTEND:
      case SIGN_EXTEND:
        if (GET_CODE (XEXP(x, 0)) == ZERO_EXTEND || GET_CODE (XEXP(x, 0)) == SIGN_EXTEND) return false;
        if (m68k_costs_engine (XEXP(x, 0), GET_MODE(XEXP(x, 0)), outer_code, opno, total, speed)) {
            *total += COST_TABLE[IDX_EXTEND_EXTRA];
            return true;
        }
        return false;
      case CONST_INT:
        {
          int kind = const_int_cost (INTVAL (x));
          bool is_long = GET_MODE_SIZE (mode) > 2;
          if (kind == 0) {
            if (COST_IS_UNDEFINED (IDX_CONST_INT_Q)) return false;
            *total = COST_TABLE[IDX_CONST_INT_Q];
          } else if (!is_long) {
            if (COST_IS_UNDEFINED (IDX_CONST_INT_W)) return false;
            *total = COST_TABLE[IDX_CONST_INT_W];
          } else if (kind == 1) {
            if (COST_IS_UNDEFINED (IDX_CONST_INT_L_1)) return false;
            *total = COST_TABLE[IDX_CONST_INT_L_1];
          } else {
            if (COST_IS_UNDEFINED (IDX_CONST_INT_L_2)) return false;
            *total = COST_TABLE[IDX_CONST_INT_L_2];
          }
          return true;
        }
      case NEG:
      case NOT:
        {
          rtx a = XEXP(x, 0);
          if (REG_P(a) || SUBREG_P(a)) {
              *total = GET_MODE_SIZE(mode) > 2 ? 6 : 4;
              return true;
          }
          /* The negation of a comparison is its value as 0 or 1, one
             insn (*cstore<mode>4_01) that is shorter than the comparison
             as 0 or -1: it costs what the comparison costs.  */
          if (code == NEG && mode == SImode
              && (GET_RTX_CLASS (GET_CODE (a)) == RTX_COMPARE
                  || GET_RTX_CLASS (GET_CODE (a)) == RTX_COMM_COMPARE)
              && GET_CODE (a) != UNORDERED && GET_CODE (a) != ORDERED
              && GET_CODE (a) != LTGT && GET_CODE (a) != UNEQ
              && GET_CODE (a) != UNGE && GET_CODE (a) != UNGT
              && GET_CODE (a) != UNLE && GET_CODE (a) != UNLT
              && (GET_MODE (XEXP (a, 0)) == QImode
                  || GET_MODE (XEXP (a, 0)) == HImode
                  || GET_MODE (XEXP (a, 0)) == SImode)
              && !TARGET_68020 && !TARGET_COLDFIRE)
            return m68k_costs_engine (a, mode, code, 0, total, speed);
          if (m68k_costs_engine (a, mode, code, 0, total, speed)) {
              *total += GET_MODE_SIZE(mode) > 2 ? 12 : 8;
              return true;
          }
          break;
        }
      case MINUS:
      case PLUS:
        {
          rtx a = XEXP(x, 0);
          rtx b = XEXP(x, 1);

          if (GET_CODE(a) == PLUS && GET_CODE(b) == CONST_INT && IN_RANGE (INTVAL(b), -128, 127)) {
              if (REG_P(XEXP(a,0)) && REG_P(XEXP(a,1))) {
                  if (COST_IS_UNDEFINED (IDX_PLUS_REG_REG)) return false;
                  *total = COST_PLUS_REG_REG + COST_TABLE[IDX_PLUS_LEA_OFFSET];
                  return true;
              }
          }

          if (SUBREG_P(a)) a = XEXP(a, 0);
          if (SUBREG_P(b)) b = XEXP(b, 0);

          if (REG_P(a) && REGNO(a) >= 8 && REGNO(a) < 16) {
              /* a base-relative symbol, with or without an offset:
                 sym:W(a4) and sym+4:W(a4) are both (d16,An) */
              if (GET_CODE(b) == CONST
                  && (GET_CODE(XEXP(b, 0)) == UNSPEC
                      || (GET_CODE(XEXP(b, 0)) == PLUS
                          && GET_CODE(XEXP(XEXP(b, 0), 0)) == UNSPEC
                          && CONST_INT_P(XEXP(XEXP(b, 0), 1))))) { *total = 8; return true; }
              if (GET_CODE(b) == CONST_INT && IN_RANGE (INTVAL(b), -32768, 32767)) { *total = 8; return true; }
          }

          if (REG_P(a) && REG_P(b)) {
              if (COST_IS_UNDEFINED (IDX_PLUS_REG_REG)) return false;
              *total = GET_MODE_SIZE(mode) > 2 ? COST_PLUS_REG_REG + 4 : COST_PLUS_REG_REG;
              return true;
          }

          /* A symbol plus a constant that is not a CONST yet.  As a
             CONST it is one operand, at the cost of a symbol.  Priced
             below that, as the add of a constant, it stays as it is, and
             the register allocator loads the constant and adds the
             symbol to it, where one lea sym+k does
             (AmigaPorts/m68k-amigaos-gcc#465).  */
          if (code == PLUS && CONST_INT_P (b)
              && m68k_symbol_plus_const_p (a)) {
              if (COST_IS_UNDEFINED (IDX_PLUS_OTHER)
                  || COST_IS_UNDEFINED (IDX_SYMBOL)) return false;
              *total = (GET_MODE_SIZE (mode) > 2
                        ? COST_PLUS_OTHER + 4 : COST_PLUS_OTHER);
              *total = MAX (*total, COST_SYMBOL + 4);
              return true;
          }

          if (GET_CODE(b) == CONST_INT) {
              HOST_WIDE_INT i = INTVAL(b);
              if (REG_P(a) && (USE_MOVQ(i) || (REGNO(a) >= 8 && REGNO(a) < 16 && IN_RANGE (i, -32768, 32767)))) {
                  if (COST_IS_UNDEFINED (IDX_PLUS_REG_CONSTQ)) return false;
                  *total = GET_MODE_SIZE(mode) > 2 ? COST_PLUS_REG_CONSTQ + 4 : COST_PLUS_REG_CONSTQ;
              } else {
                  if (COST_IS_UNDEFINED (IDX_PLUS_OTHER)) return false;
                  *total = GET_MODE_SIZE(mode) > 2 ? COST_PLUS_OTHER + 4 : COST_PLUS_OTHER;
              }
              return true;
          }

          if (GET_CODE(b) == SYMBOL_REF || (GET_CODE(b) == CONST && GET_CODE(XEXP(b,0)) == PLUS && GET_CODE(XEXP(XEXP(b,0),0)) == SYMBOL_REF)) {
              if (COST_IS_UNDEFINED (IDX_PLUS_OTHER)
                  || COST_IS_UNDEFINED (IDX_SYMBOL)) return false;
              /* add.l #sym,An holds the symbol, so it costs no less than
                 a load of the symbol.  Else a constant in a register
                 plus the symbol looks cheaper than one lea sym+k, and
                 late_combine does not put the two together again.  */
              *total = MAX (COST_PLUS_OTHER + 4, COST_SYMBOL + 4);
              return true;
          }

          if (!m68k_costs_engine (a, mode, code, 0, total, speed)) break;
          if (!m68k_costs_engine (b, mode, code, 1, &total2, speed)) break;

          *total += total2 + (GET_MODE_SIZE(mode) > 2 ? COST_TABLE[IDX_PLUS_LONG_EXTRA] : COST_TABLE[IDX_PLUS_SHORT_EXTRA]);
          return true;
        }
      case COMPARE:
      case AND:
      case XOR:
      case IOR:
        {
          rtx a = XEXP(x, 0);
          rtx b = XEXP(x, 1);
          /* iorsi_zext: or.w or or.b into the low part of the register,
             with no extension.  Priced as a long operation on an extended
             operand, it costs more than the zero-extending load and the
             or.l it replaces, so combine keeps those.  */
          if (code == IOR && mode == SImode && GET_CODE (a) == ZERO_EXTEND
              && (REG_P (b) || SUBREG_P (b))
              && (GET_MODE (XEXP (a, 0)) == QImode
                  || GET_MODE (XEXP (a, 0)) == HImode)
              && m68k_costs_engine (XEXP (a, 0), GET_MODE (XEXP (a, 0)),
                                    code, 1, total, speed))
            {
              *total += 6;
              return true;
            }
          if (GET_CODE(b) == CONST_INT) {
              /* On the 68000 and 68010, a long and of a data register with
                 a constant whose high word is all ones is output as and.w
                 (output_andsi3): 8 cycles, as and.l between registers
                 below.  Priced as a long constant operand, it costs as
                 much as a dozen shifts, and combine keeps three shifts
                 for (x >> 1) & -4.  */
              if (speed && code == AND && REG_P (a)
                  && mode == SImode
                  && (INTVAL (b) | 0xffff) == -1
                  && !TARGET_COLDFIRE
                  && (m68k_tune == u68000 || m68k_tune == u68010))
                {
                  if (COST_IS_UNDEFINED (IDX_REG_SRC)) return false;
                  *total = COST_TABLE[IDX_REG_SRC] + 4;
                  return true;
                }
              if (REG_P(a)) {
                  if (COST_IS_UNDEFINED (IDX_LOGIC_REG_CONST)) return false;
                  *total = GET_MODE_SIZE(mode) > 2 ? COST_LOGIC_REG_CONST + 6 : COST_LOGIC_REG_CONST;
                  return true;
              }
              if (m68k_costs_engine (a, mode, code, 0, total, speed)) {
                  *total += GET_MODE_SIZE(mode) > 2 ? 20 : 12;
                  return true;
              }
          } else if (REG_P(a)) {
              if (m68k_costs_engine (b, mode, code, 1, total, speed)) {
                  *total += GET_MODE_SIZE(mode) > 2 ? 4 : (code == XOR ? 8 : 6);
                  return true;
              }
          } else if (REG_P(b)) {
              if (m68k_costs_engine (a, mode, code, 1, total, speed)) {
                  *total += GET_MODE_SIZE(mode) > 2 ? 12 : 8;
                  return true;
              }
          }

          if (m68k_costs_engine (a, mode, code, 0, total, speed)
              && m68k_costs_engine (b, mode, code, 1, &total2, speed)) {
              *total += total2 + (GET_MODE_SIZE(mode) > 2 ? 4 : (code == XOR ? 8 : 6));
              return true;
          }
          break;
        }
      case MEM:
        {
          rtx y = XEXP (x, 0);
          int yc = GET_CODE (y);
          int idx = IDX_MEM_OTHER;

          if (yc == REG || yc == PRE_INC || yc == POST_INC || yc == POST_DEC || yc == PRE_DEC)
            idx = IDX_MEM_REG;
          else if (yc == CONST_INT || yc == SYMBOL_REF
                   || (yc == PLUS && GET_CODE (XEXP (y, 0)) == SYMBOL_REF))
            idx = IDX_MEM_OTHER;
          else if (yc == PLUS)
            {
              rtx a0 = XEXP (y, 0);
              rtx a1 = XEXP (y, 1);
              if (REG_P (a0) && CONST_INT_P (a1))
                {
                  HOST_WIDE_INT off = INTVAL (a1);
                  idx = (off >= -32768 && off <= 32767)
                          ? IDX_MEM_PLUS_REG_DISP     /* (d16,An) - same cost as (An) */
                          : IDX_MEM_PLUS_REG_REG;     /* out-of-range: needs extra add */
                }
              /* A register and a symbol: a 32-bit base displacement in
                 the full extension format, so no cheaper than (d16,An).
                 Otherwise a pass that reaches past a pointer to the
                 register and symbol it was made of sees a gain.  */
              /* A scaled index and a symbol, (bd,Xn*8), is the same
                 format.  Both cost a little more than (d16,An): priced
                 the same, fwprop folds a pointer into each of its loads,
                 and combine can't move a constant row offset out of the
                 index any more; priced as indexed, a pass scales the
                 index into a register to get the cheaper form.  */
              else if ((REG_P (a0)
                        || ((GET_CODE (a0) == MULT || GET_CODE (a0) == ASHIFT)
                            && REG_P (XEXP (a0, 0))
                            && CONST_INT_P (XEXP (a0, 1))))
                       && CONSTANT_P (a1))
                {
                  if (COST_IS_UNDEFINED (IDX_MEM_OTHER)
                      || COST_IS_UNDEFINED (IDX_MEM_PLUS_REG_DISP))
                    return false;
                  *total = MAX (COST_TABLE[IDX_MEM_OTHER],
                                COST_TABLE[IDX_MEM_PLUS_REG_DISP]) + 1;
                  if (mode != QImode && mode != HImode)
                    *total += COST_TABLE[IDX_MEM_LONG_EXTRA];
                  return true;
                }
              else
                idx = IDX_MEM_PLUS_REG_REG;       /* (An,Xn) or (plus (plus reg reg) c) */
            }
          else
            idx = IDX_MEM_PLUS_REG_REG;

          if (COST_IS_UNDEFINED (idx)) return false;
          *total = COST_TABLE[idx];
          /* (An) is never slower than (d16,An).  A table that says it is
             makes every pass replace a pointer in a register with the
             address it was computed from.  */
          if (idx == IDX_MEM_REG && !COST_IS_UNDEFINED (IDX_MEM_PLUS_REG_DISP))
            *total = MIN (*total, COST_TABLE[IDX_MEM_PLUS_REG_DISP]);
          if (mode != QImode && mode != HImode)
            *total += COST_TABLE[IDX_MEM_LONG_EXTRA];
          if (opno && yc == PRE_DEC)
            *total += COST_TABLE[IDX_MEM_PREDEC_EXTRA];
          return true;
        }
      default:
        break;
      }
    return false;
}
   
/* DImode wrapper: SBF was designed for 32-bit operands; on DImode
   (emulated 64-bit) the cost is approximately doubled. */
static bool
m68k_costs_engine_di (rtx x, machine_mode mode, int outer_code,
                      int opno, int *total, bool speed)
{
  bool r = m68k_costs_engine (x, mode, outer_code, opno, total, speed);
  /* A DImode operation takes two SImode ones, but a widening multiply
     and its high half are already priced as what they take.  */
  if (r && mode == DImode
      && !m68k_widening_mult_p (x) && !m68k_widening_mult_high_p (x))
    *total *= 2;
  /* A logical shift of a DImode register by 32 or more is, as one insn,
     the SImode shift of one word, a move of it to the other word and a
     clear: ashldi_const and lshrdi_const emit them.  The size tables have
     the shifts at 0, so it came out free.  lower-subreg splits such a
     shift into its SImode parts when the whole costs no less than they
     do, and at -Os it kept it whole: its operand then stays a DImode
     pseudo, both words of which are loaded and copied where one is
     used.  */
  if (r && !speed && mode == DImode
      && (GET_CODE (x) == ASHIFT || GET_CODE (x) == LSHIFTRT)
      && CONST_INT_P (XEXP (x, 1))
      && INTVAL (XEXP (x, 1)) >= 32)
    *total += 2 * (COST_TABLE[IDX_REG_SRC] + COST_TABLE[IDX_REG_DST]);
  return r;
}

/* ============================================
   Exported entry point
   ============================================ */

bool
m68k_costs (rtx x,
	    machine_mode mode,
	    int outer_code,
	    int opno,
	    int *total,
	    bool speed)
{
    static bool initialized;
    if (!initialized)
      {
        initialized = true;
        m68k_init_costs (speed);
      }

    /* The engine writes operand costs to *TOTAL as it goes.  When it then
       gives up, rtx_cost adds the cost of every operand to *TOTAL, so that
       must be the default again.  */
    int dflt = *total;
    if (m68k_costs_engine_di (x, mode, outer_code, opno, total, speed))
      return true;
    *total = dflt;
    return false;
}
