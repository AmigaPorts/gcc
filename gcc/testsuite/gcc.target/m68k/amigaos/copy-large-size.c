/* { dg-do compile } */
/* { dg-options "-Os -m68060" } */

/* At -Os a copy is a dbra loop of 4 moves at any length its 16-bit
   counter reaches, 1 MB...  */
struct block2k { unsigned int v[512]; };
void copy2k (struct block2k *d, const struct block2k *s) { *d = *s; }

/* ... and a call beyond that.  */
struct block1m { unsigned int v[300000]; };
void copy1m (struct block1m *d, const struct block1m *s) { *d = *s; }

/* { dg-final { scan-assembler-times "dbra" 1 } } */
/* { dg-final { scan-assembler-times "memcpy" 1 } } */
