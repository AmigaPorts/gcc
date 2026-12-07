/* { dg-do compile } */
/* { dg-options "-Os -m68000" } */

/* At -Os a block is one store in a dbra loop, up to 1024 stores.
   __builtin_memset takes the pointer as void *, so its alignment is
   unknown here, the stores are bytes on the 68000, and the loop goes up
   to 1 KB.  */
struct block96 { long v[24]; };
void clear96 (struct block96 *d) { __builtin_memset (d, 0, sizeof *d); }

/* Above that it is a call: memset aligns the pointer and stores longs,
   several times faster than the byte loop.  */
struct block8k { long v[2048]; };
void clear8k (struct block8k *d) { __builtin_memset (d, 0, sizeof *d); }

struct block512k { long v[131072]; };
void clear512k (struct block512k *d) { __builtin_memset (d, 0, sizeof *d); }

/* A struct assignment keeps the struct's word alignment: the stores are
   longs, and the loop goes up to 4 KB.  */
struct block4k { long v[1024]; };
void clear4k_aligned (struct block4k *d) { *d = (struct block4k) {}; }

/* Above that it is a call as well: memset's loop is faster on larger
   blocks.  */
void clear8k_aligned (struct block8k *d) { *d = (struct block8k) {}; }

/* { dg-final { scan-assembler-times {clr\.l \(a[0-7]\)\+\n} 1 } } */
/* { dg-final { scan-assembler-times {clr\.b \(a[0-7]\)\+\n} 1 } } */
/* { dg-final { scan-assembler-times "dbra" 2 } } */
/* { dg-final { scan-assembler-times "_memset" 3 } } */
