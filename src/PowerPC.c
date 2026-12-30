/**********************************************************
 **
 ** PowerPC information
 **
 ** Emu68 can run a second JIT for PowerPC on a core of its
 ** own, used through powerpc.library (in the Emu68 ROM with
 ** dtoverlay=emu68,ppc_enable). The library must be the one
 ** of the running Emu68 core.
 **
 ** No PowerPC code of ours: the test is a real call of the
 ** library's GetInfo() on the PowerPC side. RunPPC() waits
 ** for ever when the PowerPC core is lost, therefore a
 ** process of its own makes the calls and they are waited
 ** for with a time limit.
 **
 **********************************************************/

#include <stdio.h>
#include <string.h>

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/libraries.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <devices/timer.h>
#include <utility/tagitem.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/timer.h>
#include <inline/macros.h>

#include "Core.h"
#include "DeviceTree.h"
#include "PowerPC.h"

/**********************************************************
 **
 ** The part of powerpc.library used here (powerpc/powerpc.h
 ** and inline/powerpc.h of
 ** https://github.com/michalsc/powerpc.library)
 **
 **********************************************************/

struct PPCArgs
{
	APTR  PP_Code;
	LONG  PP_Offset;
	ULONG PP_Flags;
	APTR  PP_Stack;
	ULONG PP_StackSize;
	ULONG PP_Regs[15];
	ULONG PP_FRegs[16];      /* DOUBLE PP_FRegs[8] */
};

#define PPERR_SUCCESS       (0)

#define LVO_PPC_GETINFO     (-594)   /* a PowerPC function of the library */

#define GETINFO_TAGS        (TAG_USER + 0x102000)
#define GETINFO_CPU         (GETINFO_TAGS + 0)
#define GETINFO_PVR         (GETINFO_TAGS + 1)
#define GETINFO_CPUCLOCK    (GETINFO_TAGS + 7)

#define CPUF_G3             (1UL << 21)
#define CPUF_EMU68          (1UL << 28)

#define RunPPC(args) \
	LP1(0x1e, LONG, RunPPC, struct PPCArgs *, args, a0, , PowerPCBase)
#define AllocVec32(size, attributes) \
	LP2(0x36, APTR, AllocVec32, ULONG, size, d0, ULONG, attributes, d1, , PowerPCBase)
#define FreeVec32(memory) \
	LP1NR(0x3c, FreeVec32, APTR, memory, a1, , PowerPCBase)

/**********************************************************
 **
 ** DEFINES
 **
 **********************************************************/

#define WORKER_NAME     "Emu68Info PowerPC"
#define WORKER_STACK    (8192)
#define WAIT_STEP       (5)                        /* ticks */
#define WAIT_TICKS      (5 * TICKS_PER_SECOND)
#define ROUND_TRIPS     (5)

/**********************************************************
 **
 ** GLOBALS
 **
 **********************************************************/

struct Device * TimerBase = NULL;

STATIC struct Library * PowerPCBase = NULL;
STATIC struct TagItem * InfoTags = NULL;

/* Written by the worker, read once Done is set */

STATIC volatile BOOL  Done;
STATIC volatile LONG  Error;
STATIC volatile ULONG RoundTrip;                   /* shortest, in E clock ticks */

/**********************************************************
 **
 ** Worker()
 **
 ** The process that calls the PowerPC. It takes no signal:
 ** RunPPC() passes the caller's signals on to the PowerPC.
 **
 **********************************************************/

STATIC VOID Worker(VOID)
{
	static struct PPCArgs args;
	ULONG i;

	args.PP_Code    = PowerPCBase;
	args.PP_Offset  = LVO_PPC_GETINFO;
	args.PP_Regs[0] = (ULONG)PowerPCBase;          /* r3 */
	args.PP_Regs[1] = (ULONG)InfoTags;             /* r4 */

	/* The first call also creates the PowerPC task of this process: not timed */

	Error = RunPPC(&args);

	for (i = 0; i < ROUND_TRIPS && Error == PPERR_SUCCESS; i++)
	{
		struct EClockVal before, after;

		args.PP_Regs[0] = (ULONG)PowerPCBase;
		args.PP_Regs[1] = (ULONG)InfoTags;

		ReadEClock(&before);
		Error = RunPPC(&args);
		ReadEClock(&after);

		if (i == 0 || after.ev_lo - before.ev_lo < RoundTrip)
		{
			RoundTrip = after.ev_lo - before.ev_lo;
		}
	}

	/* Forbid() lasts until this process is gone: its code may then be unloaded */

	Forbid();
	Done = TRUE;
}

/**********************************************************
 **
 ** PrintLibrary()
 **
 ** The id string of a library, without "$VER:" and the line end
 **
 **********************************************************/

STATIC VOID PrintLibrary(CONST_STRPTR label, struct Library * library)
{
	CONST_STRPTR s = library->lib_IdString ? (CONST_STRPTR)library->lib_IdString : (CONST_STRPTR)"?";
	ULONG n = 0;

	if (!strncmp(s, "$VER:", 5))
	{
		s += 5;

		while (*s == ' ')
		{
			s++;
		}
	}

	while (s[n] && s[n] != '\r' && s[n] != '\n')
	{
		n++;
	}

	printf("%-17s: %.*s\n", label, (int)n, s);
}

/**********************************************************
 **
 ** TestPowerPC()
 **
 ** Calls the PowerPC and prints what it says
 **
 **********************************************************/

STATIC ULONG TestPowerPC(VOID)
{
	STATIC struct timerequest timer;
	ULONG result = RETURN_FAIL;
	ULONG ticks = 0;

	if (OpenDevice(TIMERNAME, UNIT_MICROHZ, (struct IORequest *)&timer, 0))
	{
		printf("Cant open " TIMERNAME "!\n");

		return (result);
	}

	TimerBase = timer.tr_node.io_Device;

	InfoTags[0].ti_Tag = GETINFO_CPU;
	InfoTags[1].ti_Tag = GETINFO_PVR;
	InfoTags[2].ti_Tag = GETINFO_CPUCLOCK;
	InfoTags[3].ti_Tag = TAG_DONE;

	Done = FALSE;

	if (!CreateNewProcTags(
		NP_Entry, (ULONG)Worker,
		NP_Name, (ULONG)WORKER_NAME,
		NP_StackSize, WORKER_STACK,
		TAG_DONE))
	{
		printf("Cant start the PowerPC test process!\n");
	}
	else
	{
		while (!Done && ticks < WAIT_TICKS)
		{
			Delay(WAIT_STEP);
			ticks += WAIT_STEP;
		}

		if (!Done)
		{
			/* The process is still in RunPPC(): what it uses must stay, the code of this
			   command included. The shell is told not to unload it */

			struct CommandLineInterface * cli = Cli();

			if (cli)
			{
				cli->cli_Module = 0;
			}

			printf("PPC-Test         : FAILED, the PowerPC does not answer\n");

			InfoTags = NULL;                       /* not freed */

			return (RETURN_ERROR);
		}

		if (Error != PPERR_SUCCESS)
		{
			printf("PPC-Test         : FAILED, RunPPC() error %ld\n", Error);
			result = RETURN_ERROR;
		}
		else
		{
			struct EClockVal now;
			ULONG frequency = ReadEClock(&now);
			ULONG cpu = InfoTags[0].ti_Data;
			ULONG mhz = InfoTags[2].ti_Data / 1000000;

			printf("PowerPC          : %s%s, PVR 0x%08lx\n",
				(cpu & CPUF_G3) ? "G3" : "unknown",
				(cpu & CPUF_EMU68) ? " (Emu68)" : "",
				InfoTags[1].ti_Data);

			if (mhz)
			{
				printf("PPC-Clock        : %lu MHz (G3 equivalent, measured by powerpc.library)\n", mhz);
			}
			else
			{
				printf("PPC-Clock        : not measured yet\n");
			}

			printf("PPC-Test         : OK, round trip %lu us\n",
				(ULONG)((unsigned long long)RoundTrip * 1000000 / frequency));

			result = RETURN_OK;
		}
	}

	TimerBase = NULL;
	CloseDevice((struct IORequest *)&timer);

	return (result);
}

/**********************************************************
 **
 ** GetPowerPC()
 **
 **********************************************************/

ULONG GetPowerPC(VOID)
{
	STATIC UBYTE core[256];
	struct Library * WarpBase;
	ULONG result = RETURN_WARN;

	printf("\n" ANSI_B "PowerPC information:" ANSI_N "\n\n");

	if (!(PowerPCBase = OpenLibrary("powerpc.library", 0)))
	{
		printf("PowerPC          : none (no powerpc.library: it is in the Emu68 ROM with dtoverlay=emu68,ppc_enable)\n\n");

		return (result);
	}

	/* The library must be the one of the running core: show both */

	if (GetPropStr(core, "/emu68", "idstring"))
	{
		CONST_STRPTR s = core;

		if (!strncmp(s, "$VER:", 5))
		{
			s += 5;

			while (*s == ' ')
			{
				s++;
			}
		}

		printf("Emu68            : %s\n", s);
	}

	PrintLibrary("PPC-Library", PowerPCBase);

	InfoTags = AllocVec32(4 * sizeof(struct TagItem), MEMF_PUBLIC | MEMF_CLEAR);

	if (InfoTags)
	{
		result = TestPowerPC();
	}

	/* WarpOS software opens warp.library to know that it is there; on Emu68 it is empty */

	if (WarpBase = OpenLibrary("warp.library", 0))
	{
		PrintLibrary("WarpOS", WarpBase);
		CloseLibrary(WarpBase);
	}
	else
	{
		printf("WarpOS           : no warp.library\n");
	}

	printf("\n");

	/* After a test without answer the worker still uses the library and the tags */

	if (InfoTags)
	{
		FreeVec32(InfoTags);
		InfoTags = NULL;
		CloseLibrary(PowerPCBase);
	}

	return (result);
}

/**********************************************************
 **
 ** END OF FILE
 **
 **********************************************************/
