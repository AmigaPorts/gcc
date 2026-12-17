// An explicit register for a parameter of a built-in function, also in the
// calls that gcc generates itself.
// { dg-do compile }
// { dg-options "-O2 -fomit-frame-pointer" }

typedef __SIZE_TYPE__ size_t;

extern "C" {
size_t strlen (const char *s __asm ("a1")) noexcept;
void *memcpy (void *d __asm ("a0"), const void *s __asm ("a1"),
	      size_t n __asm ("d1")) noexcept;
}

size_t f1 (const char *s) { return strlen (s) + 1; }
struct big { char c[5000]; };
void f2 (big *a, const big *b) { *a = *b; }

// { dg-final { scan-assembler-times {move\.l 4\(sp\),a1\n\t[jb]sr(?:\.l)? _strlen} 1 } }
// { dg-final { scan-assembler {,d1\n} } }
// { dg-final { scan-assembler-not {-\(sp\)} } }
