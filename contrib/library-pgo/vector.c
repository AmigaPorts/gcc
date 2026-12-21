// SPDX-License-Identifier: GPL-3.0-or-later
/* Each invocation consumes one big-endian vector.  The host computes
   the complete expected output independently, including training.  */
#if defined(STRINGS) || defined(MEMORY)
#define __NO_INLINE__
#endif
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#ifdef OBJC
#include <objc/runtime.h>
#endif
#ifdef KEYS
#include "gthr-amigaos.h"
#endif
#ifdef MUTEX
#include <pthread.h>
#endif
#ifdef RTTI
struct Base { virtual ~Base () = default; };
struct Left : Base {};
struct Right : Base {};

static bool __attribute__ ((noinline, noipa))
is_left (Base *p)
{
  return dynamic_cast<Left *> (p) != nullptr;
}
#endif
#ifdef DEFLATE
#include <zlib.h>
#endif
#ifdef IMAGE
#include <png.h>
#endif
#ifdef MATCH
#include <fnmatch.h>
#endif
#ifdef CONTAINERS
#include <list>
#include <map>
#endif
#ifdef AMIGA
extern unsigned long FastRand (unsigned long);
extern unsigned long RangeRand (unsigned long);
extern unsigned long RangeSeed;
#endif

static uint32_t values[4096];

#ifdef SEARCH
static int
compare (const void *a, const void *b)
{
  uint32_t x = *(const uint32_t *) a, y = *(const uint32_t *) b;
  return (x > y) - (x < y);
}
#endif

static int
work (size_t count)
{
#if defined DEFLATE || defined IMAGE
  static unsigned char encoded[32768];
#ifdef DEFLATE
  uLongf size = sizeof encoded, bytes = sizeof values;
  if (compress2 (encoded, &size, (Bytef *) values, count * 4, 6) != Z_OK)
    return 1;
  memset (values, 0, sizeof values);
  return uncompress ((Bytef *) values, &bytes, encoded, size) != Z_OK
	 || bytes != count * 4;
#else
  png_image image = { 0 };
  image.version = PNG_IMAGE_VERSION;
  image.width = count / 32;
  image.height = 32;
  image.format = PNG_FORMAT_RGBA;
  png_alloc_size_t size = sizeof encoded;
  if (!png_image_write_to_memory (&image, encoded, &size, 0, values, 0, NULL))
    return 1;
  memset (values, 0, sizeof values);
  if (!png_image_begin_read_from_memory (&image, encoded, size))
    return 1;
  image.format = PNG_FORMAT_RGBA;
  if (PNG_IMAGE_SIZE (image) != count * 4)
    return 1;
  return !png_image_finish_read (&image, NULL, values, 0, NULL);
#endif
#elif defined KEYS
  __gthread_key_t key;
  if (__gthread_key_create (&key, NULL))
    return 1;
  for (size_t j = 0; j < count; ++j)
    {
      if (__gthread_setspecific (key, &values[j]))
	return 1;
      uint32_t *v = __gthread_getspecific (key);
      if (v != &values[j])
	return 1;
      ++*v;
    }
  return __gthread_key_delete (key);
#elif defined MUTEX
  pthread_mutex_t lock;
  if (pthread_mutex_init (&lock, NULL))
    return 1;
  for (size_t j = 0; j < count; ++j)
    {
      if (values[j] % 4 ? pthread_mutex_lock (&lock) : pthread_mutex_trylock (&lock))
	return 1;
      ++values[j];
      if (pthread_mutex_unlock (&lock))
	return 1;
    }
  return pthread_mutex_destroy (&lock);
#elif defined SEARCH
  qsort (values, count, sizeof *values, compare);
  for (size_t j = 0; j < count; ++j)
    {
      uint32_t key = values[j];
      uint32_t *hit = (uint32_t *) bsearch (&key, values, count,
					    sizeof key, compare);
      if (!hit || *hit != key)
	return 1;
    }
#elif defined CONTAINERS
  std::map<uint32_t, unsigned> freq;
  std::list<uint32_t> keys;
  for (size_t j = 0; j < count; ++j)
    {
      ++freq[values[j]];
      keys.push_back (values[j]);
    }
  keys.sort ();
  size_t k = 0;
  for (auto key : keys)
    {
      auto it = freq.find (key);
      if (it == freq.end ())
	return 1;
      values[k++] = key;
      if (!--it->second)
	freq.erase (it);
    }
  return !freq.empty () || k != count;
#else
  for (size_t j = 0; j < count; ++j)
    {
      uint32_t x = values[j];
#ifdef OBJC
      const char *names[] = { "draw:", "display", "setTitle:", "update" };
      const char *name = names[x % 4];
      SEL sel = sel_registerName (name);
      if (!sel || strcmp (sel_getName (sel), name))
	return 1;
      values[j] = strlen (sel_getName (sel));
#elif defined ATOMIC
      struct record { uint32_t a, b, c; };
      static struct record slot;
      struct record input = { x, 1, x + 1 }, output;
      __atomic_store (&slot, &input, __ATOMIC_RELEASE);
      __atomic_load (&slot, &output, __ATOMIC_ACQUIRE);
      if (output.a + output.b != output.c)
	return 1;
      values[j] = output.c;
#elif defined RTTI
      Left left;
      Right right;
      values[j] = is_left (x % 3 ? (Base *) &left : (Base *) &right);
#elif defined MEMORY
      unsigned char a[1100], b[1100];
      size_t n = x % 1024 + 1;
      unsigned char *p = a + (x & 3);
      memset (p, x, n);
      memcpy (b, p, n);
      if (memcmp (p, b, n) || !memchr (b, x, n))
	return 1;
      memmove (b + 1, b, n);
      if (memcmp (p, b + 1, n))
	return 1;
      values[j] = n * 256 + b[n];
#elif defined STRINGS
      char a[128], b[128];
      snprintf (a, sizeof a, "DH%u:projects/data/file%lu.%s",
		(unsigned) (x % 4), (unsigned long) x, x & 1 ? "c" : "o");
      strcpy (b, a);
      if (strcmp (a, b) || strncmp (b, "DH", 2) || !strchr (a, ':')
	  || !strstr (b, "/data/") || strstr (a, ".h"))
	return 1;
      char *ext = strrchr (a, '.');
      if (!ext)
	return 1;
      values[j] = strlen (a) * 256 + ext[1];
#elif defined NUMBERS
      char buf[64], *end;
      long v = (long) x - 500000;
      snprintf (buf, sizeof buf, " %ld,%lx", v, (unsigned long) x);
      long a = strtol (buf, &end, 10);
      if (*end != ',')
	return 1;
      unsigned long b = strtoul (end + 1, &end, 16);
      if (*end || a != v || b != x)
	return 1;
      values[j] = (uint32_t) a + b;
#elif defined CALENDAR
      time_t t = 630720000L + x * 997;
      struct tm tm;
      if (!gmtime_r (&t, &tm))
	return 1;
      values[j] = (tm.tm_year + 1900) * 10000 + (tm.tm_mon + 1) * 100 + tm.tm_mday;
#elif defined MATH
      double v = ((long) x - 500000) / 16.0;
      values[j] = (long) round (v) * 3 + (long) trunc (v);
#elif defined HEAP
      size_t n = (x % 2048) + 1;
      unsigned char *p = x & 1 ? calloc (n, 1) : malloc (n);
      if (!p || ((x & 1) && p[n - 1]))
	return 1;
      memset (p, x, n);
      unsigned char *q = realloc (p, n + 128);
      if (!q || q[n - 1] != (unsigned char) x)
	return 1;
      values[j] = n * 256 + q[n - 1];
      free (q);
#elif defined MATCH
      char path[64];
      snprintf (path, sizeof path, "src/m%lu.%s", (unsigned long) x,
		x & 1 ? "c" : "h");
      values[j] = (fnmatch ("src/m[0-9]*.c", path, 0) == 0)
		  + 2 * (fnmatch ("src/*.?", path, 0) == 0);
#elif defined AMIGA
      RangeSeed = FastRand (x * 8191u);
      values[j] = RangeRand (256);
#else
#error Missing workload
#endif
    }
#endif
  return 0;
}

int
main (int argc, char **argv)
{
  if (argc != 2)
    return 2;
  FILE *in = fopen ("PROGDIR:input", "rb");
  if (!in)
    return 3;
  size_t count = fread (values, sizeof *values, 4096, in);
  if (!count || ferror (in) || fclose (in) || work (count))
    return 4;
  FILE *out = fopen ("PROGDIR:output", "wb");
  if (!out || fwrite (values, sizeof *values, count, out) != count)
    return 5;
  return fclose (out) != 0;
}
