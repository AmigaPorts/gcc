/* gas shortens the location advances in the unwind tables: none of the
   advances in this file takes the 4-byte form that gcc writes, and exceptions
   unwind through advances of each shorter form.  vasm leaves them alone.  */
/* { dg-do run { target { ! m68k*-*-amigaosvasm* } } } */
/* { dg-options "-O2 -fomit-frame-pointer" } */

extern "C" void abort ();

enum
{
  DW_CFA_nop = 0x00,
  DW_CFA_advance_loc1 = 0x02,
  DW_CFA_advance_loc2 = 0x03,
  DW_CFA_advance_loc4 = 0x04,
  DW_CFA_remember_state = 0x0a,
  DW_CFA_restore_state = 0x0b,
  DW_CFA_def_cfa = 0x0c,
  DW_CFA_def_cfa_register = 0x0d,
  DW_CFA_def_cfa_offset = 0x0e,
  DW_CFA_GNU_args_size = 0x2e
};

/* The number of advances with a delta of 6 bits, 1, 2 and 4 bytes.  */
static int advances[4];

static unsigned long
read4 (const unsigned char *p)
{
  return (unsigned long) p[0] << 24 | (unsigned long) p[1] << 16
	 | (unsigned long) p[2] << 8 | p[3];
}

static const unsigned char *
skip_uleb128 (const unsigned char *p)
{
  while (*p++ & 0x80)
    ;
  return p;
}

static void
read_advances (const unsigned char *p, const unsigned char *end)
{
  while (p < end)
    {
      unsigned char op = *p++;
      switch (op >> 6)
	{
	case 1: /* DW_CFA_advance_loc */
	  advances[0]++;
	  continue;
	case 2: /* DW_CFA_offset */
	  p = skip_uleb128 (p);
	  continue;
	case 3: /* DW_CFA_restore */
	  continue;
	}
      switch (op)
	{
	case DW_CFA_nop:
	case DW_CFA_remember_state:
	case DW_CFA_restore_state:
	  break;
	case DW_CFA_advance_loc1:
	  advances[1]++;
	  p++;
	  break;
	case DW_CFA_advance_loc2:
	  advances[2]++;
	  p += 2;
	  break;
	case DW_CFA_advance_loc4:
	  advances[3]++;
	  p += 4;
	  break;
	case DW_CFA_def_cfa:
	  p = skip_uleb128 (p);
	  /* FALLTHRU */
	case DW_CFA_def_cfa_register:
	case DW_CFA_def_cfa_offset:
	case DW_CFA_GNU_args_size:
	  p = skip_uleb128 (p);
	  break;
	default:
	  abort ();
	}
    }
}

static void
read_tables ()
{
  const unsigned char *p;
  asm ("lea __EH_FRAME_BEGIN__,%0" : "=a" (p));
  while (unsigned long length = read4 (p))
    {
      const unsigned char *entry = p + 4;
      p = entry + length;
      /* The CIE has an identifier of 0.  */
      if (read4 (entry) == 0)
	continue;
      /* The CIE pointer, the function's address and size, and the
	 augmentation data.  */
      const unsigned char *aug = entry + 12;
      read_advances (aug + 1 + aug[0], p);
    }
}

struct counter
{
  int *count;
  ~counter () { ++*count; }
};

__attribute__ ((noipa)) void
thrower (int a, int b, int c)
{
  throw a + b + c;
}

/* The CFA offset changes in the prologue, and SIZE bytes later where the
   call pushes its arguments.  */

template <int SIZE>
__attribute__ ((noipa)) void
pass (int *count, int a)
{
  counter c = { count };
  asm volatile (".rept %c0\n\tnop\n\t.endr" : : "n" (SIZE / 2));
  thrower (a, SIZE, 1);
  asm volatile ("" : : "r" (&c) : "memory");
}

int
main ()
{
  void (*const functions[]) (int *, int) = { pass<8>, pass<100>, pass<1000> };
  const int sizes[] = { 8, 100, 1000 };
  for (int i = 0; i < 3; i++)
    {
      int count = 0;
      try
	{
	  functions[i] (&count, i);
	  abort ();
	}
      catch (int value)
	{
	  if (value != i + sizes[i] + 1 || count != 1)
	    abort ();
	}
    }

  read_tables ();
  if (advances[0] == 0 || advances[1] == 0 || advances[2] == 0
      || advances[3] != 0)
    abort ();
  return 0;
}
