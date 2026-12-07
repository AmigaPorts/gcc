/* { dg-do compile } */
/* { dg-options "-Os -m68000" } */

/* At -Os a block is one store in a dbra loop.  The pointers' alignment
   is unknown here, so the stores are bytes on the 68000, and a byte loop
   goes up to 4 KB.  */
struct block96 { long v[24]; };
void clear96 (struct block96 *d) { __builtin_memset (d, 0, sizeof *d); }

/* Above that it is a call: memset aligns the pointer and stores longs,
   several times faster than the byte loop.  */
struct block8k { long v[2048]; };
void clear8k (struct block8k *d) { __builtin_memset (d, 0, sizeof *d); }

struct block512k { long v[131072]; };
void clear512k (struct block512k *d) { __builtin_memset (d, 0, sizeof *d); }

/* { dg-final { scan-assembler-times {clr\.b \(a[0-7]\)\+\n} 1 } } */
/* { dg-final { scan-assembler-times "dbra" 1 } } */
/* { dg-final { scan-assembler-times "_memset" 2 } } */
