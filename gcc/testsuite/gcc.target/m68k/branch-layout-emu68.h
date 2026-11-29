/* Loops for the -mbranch-layout=emu68 tests.  */

extern volatile int v[32];

#define STORE4(I) v[I] = x; v[I + 1] = x; v[I + 2] = x; v[I + 3] = x

/* A loop of more than 128 bytes that ends with a conditional branch.  */

void
long_loop (int *p)
{
  int x;
  do
    {
      x = *p++;
      STORE4 (0);
      STORE4 (4);
      STORE4 (8);
      STORE4 (12);
      STORE4 (16);
      STORE4 (20);
      STORE4 (24);
      STORE4 (28);
    }
  while (x != 0);
}
