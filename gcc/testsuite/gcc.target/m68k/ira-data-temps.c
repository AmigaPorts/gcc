/* A temporary that is set once and is best in a data register has the
   class of the data registers.  In GENERAL_REGS the allocator colors it
   last, and where 64-bit values fill the data registers it takes an
   address register: the sum of two shifts is then made with lea, and
   copied back for the exclusive or.  */
/* { dg-do compile } */
/* { dg-options "-m68030 -Os -fomit-frame-pointer" } */

typedef unsigned long long u64;
#define ROTR(x,s) (((x)>>s) | (x)<<(64-s))
#define S0(x) (ROTR((x),28) ^ ROTR((x),34) ^ ROTR((x),39))
#define S1(x) (ROTR((x),14) ^ ROTR((x),18) ^ ROTR((x),41))
#define Ch(x,y,z) (((x) & (y)) ^ ((~(x)) & (z)))
#define Maj(x,y,z) (((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)))
#define R(i,a,b,c,d,e,f,g,h) do { T1 = X[i] + h + S1(e) + Ch(e,f,g) + K[i]; h = S0(a) + Maj(a,b,c); d += T1; h += T1; } while (0)
extern const u64 K[4];
void rounds (u64 *st, const u64 *X)
{
  u64 a=st[0],b=st[1],c=st[2],d=st[3],e=st[4],f=st[5],g=st[6],h=st[7],T1;
  R(0,a,b,c,d,e,f,g,h); R(1,h,a,b,c,d,e,f,g); R(2,g,h,a,b,c,d,e,f); R(3,f,g,h,a,b,c,d,e);
  st[0]=a;st[1]=b;st[2]=c;st[3]=d;st[4]=e;st[5]=f;st[6]=g;st[7]=h;
}

/* { dg-final { scan-assembler-not "lea \\(a\[0-6\],d\[0-7\]\\.l\\),a\[0-6\]" } } */
