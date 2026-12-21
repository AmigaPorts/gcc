/* SPDX-License-Identifier: GPL-3.0-or-later
   AmigaOS hardware timing for the selective stdio experiment.  */
#include <exec/io.h>
#include <devices/timer.h>
#include <proto/exec.h>
#include <proto/timer.h>
#include <stdio.h>
#include <string.h>

struct Device *TimerBase;
extern int pgo_workload (int, char **);

int
main (int argc, char **argv)
{
  struct timerequest request = { 0 };
  struct EClockVal start, end;
  unsigned long repeat = 0;
  if (argc != 3 || !strcmp (argv[1], "train"))
    return 10;
  for (const char *p = argv[2]; *p; ++p)
    {
      if (*p < '0' || *p > '9' || repeat >= 1000)
	return 10;
      repeat = 10 * repeat + (*p - '0');
    }
  if (!repeat || repeat > 1000)
    return 10;

  if (OpenDevice ((STRPTR) "timer.device", UNIT_ECLOCK,
		  (struct IORequest *) &request, 0))
    return 20;
  TimerBase = request.tr_node.io_Device;

  /* Include file open, flush and close on each pass.  Exclude the warmup,
     device setup and reporting.  Leave the last output for the host.  */
  argv[2] = NULL;
  int failed = pgo_workload (2, argv);
  ULONG hz = ReadEClock (&start);
  for (unsigned long i = 0; !failed && i < repeat; ++i)
    failed = pgo_workload (2, argv);
  ULONG final_hz = ReadEClock (&end);
  CloseDevice ((struct IORequest *) &request);
  if (failed || !hz || final_hz != hz)
    return 20;

  /* Avoid depending on the C runtime's long long printf support.  */
  unsigned long lo = end.ev_lo - start.ev_lo;
  unsigned long hi = end.ev_hi - start.ev_hi - (end.ev_lo < start.ev_lo);
  if (!hi && !lo)
    return 20;
  printf ("case=%s repeat=%lu hz=%lu ticks=%08lx%08lx\n",
	  argv[1], repeat, (unsigned long) hz, hi, lo);
  return 0;
}
