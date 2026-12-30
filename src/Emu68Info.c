/********************************************************************
 * 
 * Emu68Info.c: the options that read the Raspberry Pi through the
 * VideoCore mailbox (MailBox.c) and the Emu68 DeviceTree
 * 
 ********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <exec/exec.h>
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <exec/resident.h>
#include <hardware/custom.h>

#include <resources/devicetree.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/devicetree.h>

#include "Main.h"
#include "Core.h"
#include "Assembly.h"
#include "DeviceTree.h"
#include "MailBox.h"
#include "Emu68Info.h"

extern struct ExecBase * SysBase;
extern APTR DeviceTreeBase;

STATIC UBYTE scratch1[PROPSTR_SIZE];
STATIC UBYTE scratch2[PROPSTR_SIZE];

/**********************************************************
 ** 
 ** PrintTitle()
 ** 
 **********************************************************/

STATIC VOID PrintTitle(STRPTR s)
{
	printf("\n" ANSI_B "%s" ANSI_N "\n\n", s);
}

/**********************************************************
 ** 
 ** GetBootArgs()
 ** 
 **********************************************************/

ULONG GetBootArgs(VOID)
{
	ULONG result = RETURN_WARN;
	
	PrintTitle("Raspberry Pi DeviceTree BootArgs:");
	
	if (GetPropStr(scratch1, "/chosen", "bootargs"))
	{
		STRPTR a = scratch1;
		STRPTR b = scratch1;
		ULONG length = strlen(scratch1);

		/* a space ends the last argument, and the string must still end after it */

		if (length > PROPSTR_SIZE - 2)
		{
			length = PROPSTR_SIZE - 2;
		}

		scratch1[length] = ' ';
		scratch1[length + 1] = '\0';

		while (b = strstr(b, " "))
		{
			if ((b - a) > 0)
			{
				printf("%.*s\n", b - a, a);
			}
			
			a = ++b;
		}
		
		printf("\n");
		
		result = RETURN_OK;
	}
	
	return (result);
}

/**********************************************************
 ** 
 ** GetBootTime()
 ** 
 **********************************************************/

ULONG GetBootTime(VOID)
{
	APTR oldSysStack;
	
	ULONG a = 0, b = 0, c = 0;
	
	if (oldSysStack = SuperState())
	{
		/* The 64-bit counter is read in two halves: read the high one again,
		   a carry from the low half between the two reads would add 2^32 ticks */

		do
		{
			b = GetCntValHi();
			a = GetCntValLo();
		}
		while (b != GetCntValHi());

		c = GetCntFreq();

		UserState(oldSysStack);
	}

	/* No frequency: no divisor (a task already in supervisor state gets no old stack) */

	if (c == 0)
	{
		return (0);
	}

	return (Div64(a, b, c));
}

/**********************************************************
 ** 
 ** GetUpTime()
 ** 
 **********************************************************/

ULONG GetUpTime(VOID)
{
	ULONG t = GetBootTime();
	ULONG h = t / 3600;
	ULONG m = (t % 3600) / 60;
	ULONG s = t % 60;

	printf("UpTime           : %ldh %ldm %lds (%ld secs)\n", 
		h, m, s, t);
	
	return (RETURN_OK);
}

/**********************************************************
 ** 
 ** GetBoardId()
 ** 
 **********************************************************/

ULONG GetBoardId(VOID)
{
	/* The revision comes from the DeviceTree, or from the mailbox without it */

	{
		ULONG revision;

		if (mbox_get_board_revision(&revision))
		{
			// board type
			return ((revision >> 4) & 0xff);
		}
	}

	return (-1);
}

/**********************************************************
 ** 
 ** GetBoardRevision()
 ** 
 **********************************************************/

ULONG GetBoardRevision(VOID)
{
	ULONG result = RETURN_WARN;
	
	{
		ULONG revision;

		if (mbox_get_board_revision(&revision))
		{
			printf("%lx\n", revision & 0x00ffffff);
			result = RETURN_OK;
		}
	}
	
	return (result);
}

/**********************************************************
 ** 
 ** GetCmdLine()
 ** 
 **********************************************************/

ULONG GetCmdLine(VOID)
{
	PrintTitle("Raspberry Pi firmware command line:");
	
	if (!MailboxBase)
	{
		mbox_init();
	}
	
	if (MailboxBase)
	{
		STRPTR s, a, b;
		
		if (!mbox_get_command_line(&s))
		{
			return (RETURN_WARN);
		}

		a = s;
		b = s;
		
		s[strlen(s)] = ' ';
		
		while (b = strstr(b, " "))
		{
			if ((b - a) > 0)
			{
				printf("%.*s\n", b - a, a);
			}
			
			a = ++b;
		}
		
		printf("\n");
	}
	
	return (RETURN_OK);
}

/**********************************************************
 ** 
 ** GetIdString()
 ** 
 **********************************************************/

STATIC STRPTR SkipVerTag(STRPTR s)
{
	/* "$VER: Emu68 1.1.0-beta.2 ...": the tag and the blanks after it are not the id */

	if (s[0] == '$' && s[1] == 'V' && s[2] == 'E' && s[3] == 'R' && s[4] == ':')
	{
		s += 5;

		while (*s == ' ')
		{
			s++;
		}
	}

	return (s);
}

ULONG GetIdString(VOID)
{
	ULONG result = RETURN_WARN;

	if (GetPropStr(scratch1, "/emu68", "idstring"))
	{
		printf("%s\n", SkipVerTag(scratch1));
		result = RETURN_OK;
	}
	
	return (result);
}

/**********************************************************
 ** 
 ** GetGitHash()
 ** 
 **********************************************************/

ULONG GetGitHash(VOID)
{
	ULONG result = RETURN_WARN;
	
	if (GetPropStr(scratch1, "/emu68", "git-hash"))
	{
		printf("%s\n", scratch1);
		result = RETURN_OK;
	}
	
	return (result);
}

/**********************************************************
 ** 
 ** GetVariant()
 ** 
 **********************************************************/

ULONG GetVariant(VOID)
{
	ULONG result = RETURN_WARN;
	
	if (GetPropStr(scratch1, "/emu68", "variant"))
	{
		printf("%s\n", scratch1);
		result = RETURN_OK;
	}
	
	return (result);
}

/**********************************************************
 ** 
 ** GetEmu68Version()
 ** 
 **********************************************************/

#define HASFLAG(value, flag) (((value) & (flag)) == (flag))

struct Emu68VersionStruct {
	ULONG ver_major;
	ULONG ver_minor;
	ULONG ver_patch;
};

ULONG GetEmu68Version(LONG * opts)
{
	APTR key, property;
	struct Emu68VersionStruct * version;
	
	if (!(key = DT_OpenKey("/emu68")))
		return RETURN_WARN;
	
	if (!(property = DT_FindProperty(key, "version")))
		return RETURN_WARN;
	
	if (DT_GetPropLen(property) < 12)
		return RETURN_WARN;
	
	if (!(version = (struct Emu68VersionStruct *)DT_GetPropValue(property)))
		return RETURN_WARN;
	
	if (opts[OPT_VERSION])
	{
		printf("Emu68 %ld.%ld.%ld\n", 
			version->ver_major,
			version->ver_minor,
			version->ver_patch);
	}
	else if (opts[OPT_MAJOR] && opts[OPT_PATCH])
	{
		printf("%ld.%ld.%ld\n", 
			version->ver_major,
			version->ver_minor,
			version->ver_patch);
	}
	else if (opts[OPT_MAJOR] && opts[OPT_MINOR])
	{
		printf("%ld.%ld\n", 
			version->ver_major,
			version->ver_minor);
	}
	else if (opts[OPT_MINOR] && opts[OPT_PATCH])
	{
		printf("%ld.%ld\n", 
			version->ver_minor,
			version->ver_patch);
	}
	else if (opts[OPT_MAJOR])
	{
		printf("%ld\n", version->ver_major);
	}
	else if (opts[OPT_MINOR])
	{
		printf("%ld\n", version->ver_minor);
	}
	else if (opts[OPT_PATCH])
	{
		printf("%ld\n", version->ver_patch);
	}
	
	return (RETURN_OK);
}

/**********************************************************
 ** 
 ** GetSDClock()
 ** 
 **********************************************************/

STATIC ULONG GetSDClock(VOID)
{
	if (GetPropStr(scratch1, "/chosen", "bootargs"))
	{
		ULONG clock = GetField(scratch1, "sd.clock=", 10);
		
		if (clock == 0)
		{
			/* the driver then uses its own default, which is unknown here */
			
			printf("SD-Clock rate    : not set (no sd.clock on the command line)\n");
		}
		else
		{
			SPrintFrequency(scratch1, clock * 1000000, FALSE);
			
			printf("SD-Clock rate    : %s\n", scratch1);
		}
	}
	
	return (RETURN_OK);
}

/**********************************************************
 ** 
 ** GetClockRate()
 ** 
 **********************************************************/

ULONG GetClockRate(VOID)
{
	ULONG result = 0;
	
	if (!MailboxBase)
	{
		mbox_init();
	}
	
	if (MailboxBase)
	{
		// ARM clock id
		
		if (mbox_get_clock_rate(3, &result, 0, 0, 0))
		{
			result /= 1000000;
		}
	}
	
	return (result);
}

/**********************************************************
 ** 
 ** GetClockRates()
 ** 
 **********************************************************/

ULONG GetClockRates(VOID)
{
	PrintTitle("Raspberry Pi clock information:");
	
	if (!MailboxBase)
	{
		mbox_init();
	}
	
	if (MailboxBase)
	{
		ULONG id;
		
		static STRPTR unknown = "Unknown";
		
		static STRPTR names[] = {
			"RESERVED",
			"EMMC",
			"UART", 
			"ARM",
			"CORE",
			"V3D",
			"H264",
			"ISP",
			"SDRAM",
			"PIXEL",
			"PWM",
			"HEVC",
			"EMMC2",
			"M2MC",
			"PIXEL_BVB",
			"VEC",
			"DISP" };
		
		printf("| %-2s | %-9s | %-5s | %-9s | %-9s | %-9s | %-9s |\n", 
			"Id",
			"Clock",
			"State",
			"Rate",
			"Measured",
			"Minimum",
			"Maximum");
		
		printf("+%s+%s+%s+%s+%s+%s+%s+\n", 
			"----",
			"-----------",
			"-------",
			"-----------",
			"-----------",
			"-----------",
			"-----------");
		
		for (id = 0x0; id < 32; id++)
		{
			ULONG state;
			
			// Clock exists ?
			
			if (!mbox_get_clock_state(id, &state))
			{
				break;
			}

			if (((state >> 1) & 1) == 0)
			{
				ULONG a, b, c, d;
				UBYTE str[4][32];   /* SPrintFrequency writes 32 bytes at most */

				if (!mbox_get_clock_rate(id, &a, &b, &c, &d))
				{
					break;
				}

				SPrintFrequency(str[0], a, TRUE);
				SPrintFrequency(str[1], b, TRUE);
				SPrintFrequency(str[2], c, TRUE);
				SPrintFrequency(str[3], d, TRUE);
				
				printf("| %02ld | %-9s | %-5s | %s | %s | %s | %s |\n", 
					id,
					(id < sizeof(names) / sizeof(names[0])) ? names[id] : unknown,
					(state & 1) ? "On" : "Off", // state
					str[0],   // rate
					str[1],   // rate measured
					str[2],   // rate minimum
					str[3]);  // rate maximum
			}
		}
		
		printf("\n");
	}
	
	return (RETURN_OK);
}

/**********************************************************
 ** 
 ** SPrint64()
 ** 
 ** A 64-bit counter given as two halves, in decimal: a long
 ** division by 10 over 16-bit digits. Returns the start of
 ** the text, which ends at the end of the buffer.
 ** 
 **********************************************************/

STATIC STRPTR SPrint64(UBYTE * buf, ULONG size, ULONG hi, ULONG lo)
{
	UBYTE * p = buf + size - 1;
	UWORD digit[4];
	ULONG i, rest;
	
	digit[0] = hi >> 16;
	digit[1] = hi;
	digit[2] = lo >> 16;
	digit[3] = lo;
	
	*p = '\0';
	
	do
	{
		rest = 0;
		
		for (i = 0; i < 4; i++)
		{
			ULONG value = (rest << 16) | digit[i];
			
			digit[i] = value / 10;
			rest = value % 10;
		}
		
		*--p = '0' + rest;
	}
	while (digit[0] | digit[1] | digit[2] | digit[3]);
	
	return (p);
}

/**********************************************************
 ** 
 ** GetCounters()
 ** 
 **********************************************************/

ULONG GetCounters(VOID)
{
	APTR oldSysStack;
	
	ULONG cnt_frq = 0;
	ULONG cnt_val_lo = 0, cnt_val_hi = 0;
	ULONG cnt_68k_lo = 0, cnt_68k_hi = 0;
	ULONG cnt_arm_lo = 0, cnt_arm_hi = 0;
	
	UBYTE buffer[128];
	
	PrintTitle("Emu68 counters information:");
	
	if (oldSysStack = SuperState())
	{
		cnt_frq = GetCntFreq();

		/* each 64-bit counter: high half, low half, high half again until it holds still */

		do
		{
			cnt_val_hi = GetCntValHi();
			cnt_val_lo = GetCntValLo();
		}
		while (cnt_val_hi != GetCntValHi());

		do
		{
			cnt_68k_hi = GetCnt68kHi();
			cnt_68k_lo = GetCnt68kLo();
		}
		while (cnt_68k_hi != GetCnt68kHi());

		do
		{
			cnt_arm_hi = GetCntArmHi();
			cnt_arm_lo = GetCntArmLo();
		}
		while (cnt_arm_hi != GetCntArmHi());
		
		UserState(oldSysStack);
	}
	
	SPrintFrequency(buffer, cnt_frq, FALSE);
	
	printf("Counter frequency        : %s\n", buffer);
	printf("Counter running value    : %s ticks\n",  SPrint64(buffer, sizeof(buffer), cnt_val_hi, cnt_val_lo));
	printf("Counter executed M68k    : %s instr.\n", SPrint64(buffer, sizeof(buffer), cnt_68k_hi, cnt_68k_lo));
	printf("Counter executed ARM     : %s instr.\n", SPrint64(buffer, sizeof(buffer), cnt_arm_hi, cnt_arm_lo));
	printf("\n");
	
	return (RETURN_OK);
}

/**********************************************************
 ** 
 ** GetDebug()
 ** 
 **********************************************************/

ULONG GetDebug(VOID)
{
	APTR oldSysStack;
	
	ULONG dbg_ctrl = 0;
	ULONG dbg_adr1 = 0;
	ULONG dbg_adr2 = 0;
	
	PrintTitle("Emu68 debug information:");
	
	if (oldSysStack = SuperState())
	{
		dbg_ctrl = GetDbgCtrl();
		dbg_adr1 = GetDbgAddrLo();
		dbg_adr2 = GetDbgAddrHi();
		
		UserState(oldSysStack);
	}
	
	printf("Debug control            : 0x%08lx\n", (dbg_ctrl));
	printf("Debug verbosity          : %s\n",      (dbg_ctrl     ) & 3 ? "Enabled" : "Disabled");
	printf("Debug disassemble        : %s\n",      (dbg_ctrl >> 2) & 1 ? "Enabled" : "Disabled");
	printf("Debug low address        : 0x%08lx\n", (dbg_adr1));
	printf("Debug high address       : 0x%08lx\n", (dbg_adr2));
	printf("\n");
	
	return (RETURN_OK);
}

/**********************************************************
 **
 ** GetDMAChannels()
 **
 ** The controllers are the nodes with a
 ** "brcm,dma-channel-mask", one level below a bus (/soc,
 ** /scb, /axi). "reg" tells which channels a node holds (one
 ** every 0x100 bytes) and their bus addresses, the mask which
 ** of them are free for the CPU, "compatible" their type:
 **
 ** - brcm,bcm2835-dma: the channels 7 and above are Lite
 **   engines (BCM2835 and BCM2711 datasheets)
 ** - brcm,bcm2711-dma: DMA4 engines
 ** - brcm,bcm2712-dma: the channels 6 and above are 40 bit
 **   ones (Linux bcm2835-dma.c)
 **
 ** The firmware of the Pi 5
 ** family does not answer the mailbox property.
 **
 **********************************************************/

#define DMA_CHANNELS (16)
#define DMA_STRIDE   (0x100)

STATIC CONST_STRPTR GetDMAType(CONST_STRPTR compatible, ULONG id)
{
	if (compatible && !strcmp(compatible, "brcm,bcm2711-dma"))
	{
		return ("DMA4");
	}

	if (compatible && !strcmp(compatible, "brcm,bcm2712-dma"))
	{
		return (id >= 6 ? "40-bit" : "DMA");
	}

	return (id >= 7 ? "DMA Lite" : "DMA");
}

ULONG GetDMAChannels(VOID)
{
	ULONG addr_low[DMA_CHANNELS];
	ULONG addr_high[DMA_CHANNELS];
	CONST_STRPTR type[DMA_CHANNELS];
	ULONG present = 0;
	ULONG mask = 0;
	ULONG id;
	APTR root, bus = NULL;

	PrintTitle("Raspberry Pi DMA information:");

	if (root = DT_OpenKey("/"))
	{
		while (bus = DT_GetChild(root, bus))
		{
			APTR adr = DT_FindProperty(bus, "#address-cells");
			APTR siz = DT_FindProperty(bus, "#size-cells");
			ULONG address_cells = adr ? *(CONST ULONG *)DT_GetPropValue(adr) : 1;
			ULONG size_cells = siz ? *(CONST ULONG *)DT_GetPropValue(siz) : 1;
			APTR node = NULL;

			while (node = DT_GetChild(bus, node))
			{
				APTR msk = DT_FindProperty(node, "brcm,dma-channel-mask");
				APTR prop = DT_FindProperty(node, "reg");
				APTR cmp = DT_FindProperty(node, "compatible");
				CONST ULONG * reg;
				ULONG low, high, first, last;

				if (!msk || !prop || address_cells == 0 || size_cells == 0 ||
					DT_GetPropLen(prop) < (address_cells + size_cells) * sizeof(ULONG))
				{
					continue;
				}

				reg = DT_GetPropValue(prop);
				low = reg[address_cells - 1];
				high = address_cells > 1 ? reg[address_cells - 2] : 0;
				first = (low & 0xfff) / DMA_STRIDE;
				last = first + reg[address_cells + size_cells - 1] / DMA_STRIDE;

				mask |= *(CONST ULONG *)DT_GetPropValue(msk);

				for (id = first; id < last && id < DMA_CHANNELS; id++)
				{
					present |= 1UL << id;
					addr_low[id] = (low & ~0xfffUL) + id * DMA_STRIDE;
					addr_high[id] = high;
					type[id] = GetDMAType(cmp ? DT_GetPropValue(cmp) : NULL, id);
				}
			}
		}
	}

	if (present == 0)
	{
		printf("The DeviceTree of this board describes no DMA channel.\n\n");

		return (RETURN_WARN);
	}

	printf("DMA mask : 0x%08lx\n\n", mask);

	printf("| %-2s | %-8s | %-8s | %-12s |\n",
		"Id",
		"Type",
		"Status",
		"Bus address");

	printf("+%s+%s+%s+%s+\n",
		"----",
		"----------",
		"----------",
		"--------------");

	for (id = 0; id < DMA_CHANNELS; id++)
	{
		UBYTE address[24];

		if (!(present & (1UL << id)))
		{
			continue;
		}

		if (addr_high[id])
		{
			snprintf(address, sizeof(address), "0x%lx%08lx", addr_high[id], addr_low[id]);
		}
		else
		{
			snprintf(address, sizeof(address), "0x%08lx", addr_low[id]);
		}

		printf("| %02ld | %-8s | %-8s | %-12s |\n",
			id, type[id], (mask & (1UL << id)) ? "Enabled" : "Disabled", address);
	}

	printf("\n");

	return (RETURN_OK);
}

/**********************************************************
 ** 
 ** GetFirmware()
 ** 
 **********************************************************/

ULONG GetFirmware(VOID)
{
	ULONG result = RETURN_WARN;
	
	if (!MailboxBase)
	{
		mbox_init();
	}
	
	if (MailboxBase)
	{
		LONG t;

		if (mbox_get_firmware_revision((ULONG*)&t))
		{
			struct tm * tm = gmtime(&t);
			STATIC CONST_STRPTR months[12] =
			{ "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
			
			/* Not strftime(): the one of libnix opens locale.library at startup */
			
			sprintf(scratch1, "%s %02d, %d %02d:%02d:%02d", months[tm->tm_mon], tm->tm_mday,
				1900 + tm->tm_year, tm->tm_hour, tm->tm_min, tm->tm_sec);
			printf("Firmware         : %s\n", scratch1);

			result = RETURN_OK;
		}
	}
	
	return (result);
}

/**********************************************************
 ** 
 ** GetJIT()
 ** 
 **********************************************************/

ULONG GetJIT(VOID)
{
	APTR oldSysStack;
	
	ULONG jit_ctrl = 0, jit_size = 0, jit_free = 0;
	ULONG jit_cmiss = 0, jit_sfthresh = 0, jit_count = 0;
	ULONG jit_flush, jit_loop,jit_range,jit_depth;
	ULONG jit_slowdownchip = 0;
	
	PrintTitle("Emu68 JIT information:");
	
	if (oldSysStack = SuperState())
	{
		jit_ctrl         = GetJitCtrl();
		jit_size         = GetJitSize();
		jit_free         = GetJitFree();
		jit_cmiss        = GetJitCMiss();
		jit_sfthresh     = GetJitSfThreshold();
		jit_count        = GetJitCount();
		jit_slowdownchip = GetJitSlowdownChip();
		
		UserState(oldSysStack);
	}
	
	jit_flush = ((jit_ctrl >>  0) & 0x0001);
	jit_loop  = ((jit_ctrl >>  4) & 0x000f);
	jit_range = ((jit_ctrl >>  8) & 0xffff);
	jit_depth = ((jit_ctrl >> 24) & 0x00ff);
	
	if (jit_loop  == 0) jit_loop  = 16;
	if (jit_depth == 0) jit_depth = 256;
	
	SPrintSize(scratch1, jit_size, FALSE);
	SPrintSize(scratch2, jit_size - jit_free, FALSE);
	
	printf("JIT control              : 0x%08lx\n", jit_ctrl);
	printf("JIT cache size           : %s (Used: %s)\n", scratch1, scratch2);
	printf("JIT cache misses         : %ld\n",     jit_cmiss);
	printf("JIT instruction depth    : %ld\n",     jit_depth);
	printf("JIT inlining range       : %ld\n",     jit_range);
	printf("JIT inline loop count    : %ld\n",     jit_loop);
	printf("JIT use soft flush       : %s\n",      jit_flush ? "Enabled" : "Disabled");
	printf("JIT soft flush threshold : %ld\n",     jit_sfthresh);
	printf("JIT units                : %ld\n",     jit_count);
	/* Bit 0 of the register: the rest holds the CCR scan depth, the slowdown ratio and flags (M68k.h, JC2B_*) */
	printf("JIT slowdown chip        : %s\n",      (jit_slowdownchip & 1) ? "Enabled" : "Disabled");
	printf("\n");
	
	return (RETURN_OK);
}

/**********************************************************
 ** 
 ** GetBoard()
 ** 
 **********************************************************/

ULONG GetBoard(VOID)
{
	PrintTitle("Raspberry Pi model information:");
	
	if (!MailboxBase)
	{
		mbox_init();
	}
	
	if (MailboxBase)
	{
		ULONG a, b, c, d;
		ULONG overVoltage;
		ULONG otpProgram;
		ULONG otpRead;
		ULONG usuned1;
		ULONG warranty;
		ULONG unused2;
		ULONG newFlag;
		ULONG memorySize;
		ULONG manufacturer;
		ULONG processor;
		ULONG boardType;
		ULONG boardRev;
		ULONG revision;
		
		static STRPTR type[] = {
			"1 Model A",             // 0x00
			"1 Model B",             // 0x01
			"1 Model A Plus",        // 0x02
			"1 Model B Plus",        // 0x03
			"2 Model B",             // 0x04
			"Alpha",                 // 0x05
			"Compute Module 1",      // 0x06
			"2 Model A",             // 0x07
			"3 Model B",             // 0x08
			"Zero",                  // 0x09
			"Compute Module 3",      // 0x0A
			"Unknown",               // 0x0B
			"Zero W",                // 0x0C
			"3 Model B Plus",        // 0x0D
			"3 Model A Plus",        // 0x0E
			"Unknown",               // 0x0F
			"Compute Module 3 Plus", // 0x10
			"4 Model B",             // 0x11
			"Zero 2 W",              // 0x12
			"400",                   // 0x13
			"Compute Module 4",      // 0x14
			"Compute Module 4S",     // 0x15
			"Unknown",               // 0x16
			"5 Model B",             // 0x17
			"Compute Module 5",      // 0x18
			"500",                   // 0x19
			"Compute Module 5 Lite", // 0x1A
			"Compute Module 0",      // 0x1B
		};

		static STRPTR proc[] = {
			"BCM2835 (VC4)",         // 0x00
			"BCM2836 (VC4)",         // 0x01
			"BCM2837 (VC4)",         // 0x02
			"BCM2711 (VC6)",         // 0x03
			"BCM2712 (VC7)",         // 0x04
			"Unknown",               // 0x05
		};
		
		static STRPTR manu[] = {
			"Sony UK",               // 0x00
			"Egoman",                // 0x01
			"Embest",                // 0x02
			"Sony Japan",            // 0x03
			"Embest",                // 0x04
			"Stadium",               // 0x05
			"Unknown",               // 0x06
		};
		
		static STRPTR memo[] = {
			"256 MB",                // 0x00
			"512 MB",                // 0x01
			"1 GB",                  // 0x02
			"2 GB",                  // 0x03
			"4 GB",                  // 0x04
			"8 GB",                  // 0x05
			"16 GB",                 // 0x06
			"Other",                 // 0x07
		};
		
		// ------------------- -------------------
		//    0    2    9    0    2    0    e    0
		// ------------------- -------------------
		// 0000 0010 1001 0000 0010 0000 1110 0000
		// ------------------- -------------------
		// NOQu uuWu FMMM CCCC PPPP TTTT TTTT RRRR
		// ------------------- -------------------
		
		if (!mbox_get_board_revision(&b))
		{
			printf("The revision of the board is not available.\n\n");

			return (RETURN_WARN);
		}

		boardRev     = (b);
		overVoltage  = (b >> 31) & 0x01; // %00000001 N
		otpProgram   = (b >> 30) & 0x01; // %00000001 O
		otpRead      = (b >> 29) & 0x01; // %00000001 Q
		usuned1      = (b >> 26) & 0x07; // %00000111 uuu
		warranty     = (b >> 25) & 0x01; // %00000001 W
		unused2      = (b >> 24) & 0x01; // %00000001 u
		newFlag      = (b >> 23) & 0x01; // %00000001 F
		memorySize   = (b >> 20) & 0x07; // %00000111 MMM
		manufacturer = (b >> 16) & 0x0f; // %00001111 CCCC
		processor    = (b >> 12) & 0x0f; // %00001111 PPPP
		boardType    = (b >>  4) & 0xff; // %11111111 TTTTTTTT
		revision     = (b >>  0) & 0x0f; // %00001111 RRRR

		(void)otpProgram; (void)otpRead; (void)usuned1;
		(void)unused2; (void)newFlag;

		if (GetPropStr(scratch1, "/emu68", "variant"))
		{
			printf("Board-Variant    : %s\n", scratch1);
		}
		
		printf("Board-Revision   : %lx (id: %ld)\n", 
			boardRev & 0x00ffffff, boardType);
		
		printf("Board-Model      : Raspberry Pi %s Rev 1.%ld\n", 
			boardType < sizeof(type) / sizeof(type[0]) ? type[boardType] : (STRPTR)"Unknown", revision);
		
		if (GetPropStr(scratch1, "/", "compatible"))
		{
			printf("Compatible       : %s\n", scratch1);
		}
		
		/* Memory code 7 means "other": the size is then in the DeviceTree, in gigabits */

		if (memorySize == 7 && GetPropInt("/chosen", "rpi-sdram-size-gbit"))
		{
			ULONG gbit = GetPropInt("/chosen", "rpi-sdram-size-gbit");

			if (gbit % 8 == 0)
			{
				printf("Board-Memory     : %lu GB\n", gbit / 8);
			}
			else
			{
				printf("Board-Memory     : %lu MB\n", gbit * 128);
			}
		}
		else
		{
			printf("Board-Memory     : %s\n", memo[memorySize]);
		}

		SPrintSize(scratch2, AvailMem(MEMF_TOTAL | MEMF_FAST), FALSE);
		printf("Amiga-Memory     : %s\n", scratch2);

		GetVideoCoreGPU();

		printf("Manufacturer     : %s\n",
			manufacturer < 7 ? manu[manufacturer] : manu[6]);
		
		/* Bit 31 of the revision code is "overvoltage NOT allowed": 0 allows it */

		printf("Over-Voltage     : %s\n",
			overVoltage ? "Not allowed" : "Allowed");

		{
			ULONG v = 0;

			if (mbox_get_voltage(VOLTAGE_ID_CORE, &v, NULL, NULL) && v)
			{
				printf("Core-Voltage     : %ld.%ld mV\n", v / 1000, (v % 1000) / 100);
			}
			else
			{
				printf("Core-Voltage     : not reported by the firmware\n");
			}
		}
		
		if (GetPropStr(scratch1, "/cpus/cpu@0", "compatible"))
		{
			if (mbox_get_clock_rate(3, &a, &b, &c, &d))
			{
				SPrintFrequency(scratch2, a, FALSE);
				printf("Processor        : %s @ %s\n", scratch1, scratch2);
			}
			else
			{
				printf("Processor        : %s\n", scratch1);
			}
		}
		
		if (GetPropStr(scratch1, "/chosen", "bootargs"))
		{
			printf("Frame-Size       : %ld x %ld",
				GetField(scratch1, ".fbwidth=",  10),
				GetField(scratch1, ".fbheight=", 10));
			
			/* On BCM2711 the PIXEL clock is not the one of the HDMI output
			   (81 MHz for a 1920x1200 picture sent at 155 MHz) */
			
			if (processor != 3 && mbox_get_clock_rate(9, &a, &b, &c, &d))
			{
				SPrintFrequency(scratch2, b, FALSE);
				printf(" @ %s", scratch2);
			}
			
			printf("\n");
		}
		
		printf("Hardware         : %s\n", 
			processor < 6 ? proc[processor] : proc[5]);
		
		GetFirmware();
		GetUpTime();
		
		if (mbox_get_board_serial(&a, &b))
		{
			printf("Serial-Number    : %08lx%08lx\n", a, b);
		}

		if (mbox_get_board_macaddr(&a, &b))
		{
			printf("MAC-Address      : %02lx:%02lx:%02lx:%02lx:%02lx:%02lx\n",
				(((a) & 0xff000000) >> 24),
				(((a) & 0x00ff0000) >> 16),
				(((a) & 0x0000ff00) >>  8),
				(((a) & 0x000000ff) >>  0),
				(((b) & 0xff000000) >> 24),
				(((b) & 0x00ff0000) >> 16));
		}

		if (mbox_get_memory(&a, &b, &c, &d))
		{
			SPrintSize(scratch1, d, FALSE);
			printf("VideoCore-Memory : %s\n", scratch1);
		}
		
		GetSDClock();
		
		printf("Warranty         : %s\n", warranty    ? "VOIDed" : "Ok");
//		printf("OTP-Program    : %s\n", otpProgram  ? "Yes"    : "No");
//		printf("OTP-Read       : %s\n", otpRead     ? "Yes"    : "No");
	}
	
	printf("\n");
	
	return (RETURN_OK);
}

/**********************************************************
 ** 
 ** GetChipset()
 ** 
 **********************************************************/

ULONG GetChipset(VOID)
{
	ULONG result = RETURN_WARN;
	
	static STRPTR proc[] = {
		"BCM2835", // 0x00
		"BCM2836", // 0x01
		"BCM2837", // 0x02
		"BCM2711", // 0x03
		"BCM2712", // 0x04
		"Unknown", // 0x05
	};
	
	{
		ULONG revision;

		if (mbox_get_board_revision(&revision))
		{
			ULONG processor = ((revision >> 12) & 0x0f);

			printf("%s\n", (processor < 6) ? proc[processor] : proc[5]);
			result = RETURN_OK;
		}
	}
	
	return (result);
}

/**********************************************************
 ** 
 ** GetMacAddress()
 ** 
 **********************************************************/

ULONG GetMacAddress(VOID)
{
	ULONG result = RETURN_WARN;
	
	if (!MailboxBase)
	{
		mbox_init();
	}
	
	if (MailboxBase)
	{
		ULONG a, b;
		
		if (!mbox_get_board_macaddr(&a, &b))
		{
			return (result);
		}

		printf("%02lx:%02lx:%02lx:%02lx:%02lx:%02lx\n",
			(((a) & 0xff000000) >> 24),
			(((a) & 0x00ff0000) >> 16),
			(((a) & 0x0000ff00) >>  8),
			(((a) & 0x000000ff) >>  0),
			(((b) & 0xff000000) >> 24),
			(((b) & 0x00ff0000) >> 16));
		
		result = RETURN_OK;
	}
	
	return (result);
}

/**********************************************************
 ** 
 ** GetMacAddresses()
 ** 
 ** The device tree first, where the firmware writes the
 ** addresses of the board at boot. Without them: the mailbox
 ** for Ethernet, the SANA-II driver for WiFi.
 ** 
 **********************************************************/

/* The part of devices/sana2.h used here: the header is not part of
   the NDK this compiler comes with */

#define S2_GETSTATIONADDRESS (CMD_NONSTD + 1)

struct IOSana2Req
{
	struct IORequest ios2_Req;
	ULONG            ios2_WireError;
	ULONG            ios2_PacketType;
	UBYTE            ios2_SrcAddr[16];
	UBYTE            ios2_DstAddr[16];
	ULONG            ios2_DataLength;
	APTR             ios2_Data;
	APTR             ios2_StatData;
	APTR             ios2_BufferManagement;
};

#define MAC_SIZE    (6)
#define WIFI_DEVICE "wifipi.device"

STATIC BOOL IsAddress(CONST UBYTE * mac)
{
	return (BOOL)((mac[0] | mac[1] | mac[2] | mac[3] | mac[4] | mac[5]) != 0);
}

STATIC VOID PrintAddress(CONST_STRPTR label, CONST UBYTE * mac)
{
	printf("%-15s: %02x:%02x:%02x:%02x:%02x:%02x\n", label,
		mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

/* The address property of the node an alias points to */

STATIC BOOL GetTreeAddress(STRPTR alias, STRPTR property, UBYTE * mac)
{
	APTR prop;
	
	if (!GetPropStr(scratch2, "/aliases", alias))
	{
		return (FALSE);
	}
	
	if (!(prop = GetProp(scratch2, property)) || DT_GetPropLen(prop) != MAC_SIZE)
	{
		return (FALSE);
	}
	
	CopyMem((APTR)DT_GetPropValue(prop), mac, MAC_SIZE);
	
	return (IsAddress(mac));
}

/* The query is made by a process of its own: an OpenDevice() of the
   driver does not return while another one is stuck in it */

#define WIFI_TIMEOUT (5 * TICKS_PER_SECOND)

STATIC UBYTE WiFiAddress[MAC_SIZE];
STATIC CONST_STRPTR WiFiError;
STATIC volatile BOOL WiFiDone;

STATIC CONST_STRPTR QueryWiFiDriver(VOID)
{
	CONST_STRPTR why = "unknown (cannot open " WIFI_DEVICE ")";
	struct MsgPort * port;
	struct IOSana2Req * request;
	
	if (port = CreateMsgPort())
	{
		if (request = (struct IOSana2Req *)CreateIORequest(port, sizeof(*request)))
		{
			if (!OpenDevice(WIFI_DEVICE, 0, (struct IORequest *)request, 0))
			{
				request->ios2_Req.io_Command = S2_GETSTATIONADDRESS;
				
				if (!DoIO((struct IORequest *)request))
				{
					/* ios2_DstAddr: the address of the chip itself */
					
					CopyMem(request->ios2_DstAddr, WiFiAddress, MAC_SIZE);
					
					why = IsAddress(WiFiAddress) ? NULL : (CONST_STRPTR)"unknown (the driver has no address)";
				}
				
				CloseDevice((struct IORequest *)request);
			}
			
			DeleteIORequest((struct IORequest *)request);
		}
		
		DeleteMsgPort(port);
	}
	
	return (why);
}

STATIC VOID WiFiWorker(VOID)
{
	WiFiError = QueryWiFiDriver();
	
	/* Forbid() lasts until this process is gone: the code it runs in is
	   not unloaded under its feet */
	
	Forbid();
	WiFiDone = TRUE;
}

/* Returns NULL with the hardware address in mac, or why there is none.
   The driver is asked only when another program has it open: a first
   open would start the radio. */

STATIC CONST_STRPTR GetWiFiAddress(UBYTE * mac)
{
	struct Library * device;
	ULONG users = 0;
	ULONG ticks;
	
	Forbid();
	
	if (device = (struct Library *)FindName(&SysBase->DeviceList, WIFI_DEVICE))
	{
		users = device->lib_OpenCnt;
	}
	
	Permit();
	
	if (!device)
	{
		return ("unknown (" WIFI_DEVICE " is not loaded)");
	}
	
	if (!users)
	{
		return ("unknown (" WIFI_DEVICE " is not in use)");
	}
	
	WiFiDone = FALSE;
	
	if (!CreateNewProcTags(
		NP_Entry,     (ULONG)WiFiWorker,
		NP_Name,      (ULONG)"Emu68Info WiFi",
		NP_StackSize, 8192,
		TAG_DONE))
	{
		return ("unknown (no memory)");
	}
	
	for (ticks = 0; !WiFiDone && ticks < WIFI_TIMEOUT; ticks += 5)
	{
		Delay(5);
	}
	
	if (!WiFiDone)
	{
		/* The process still runs our code: leave it in memory */
		
		if (Cli())
		{
			Cli()->cli_Module = 0;
		}
		
		return ("unknown (" WIFI_DEVICE " does not answer)");
	}
	
	CopyMem(WiFiAddress, mac, MAC_SIZE);
	
	return (WiFiError);
}

ULONG GetMacAddresses(VOID)
{
	ULONG result = RETURN_OK;
	UBYTE mac[MAC_SIZE], address[MAC_SIZE];
	CONST_STRPTR why;
	ULONG i;
	
	PrintTitle("Raspberry Pi MAC addresses:");
	
	if (!GetTreeAddress("ethernet0", "local-mac-address", mac))
	{
		ULONG a = 0, b = 0;
		
		if (!MailboxBase)
		{
			mbox_init();
		}
		
		if (MailboxBase && mbox_get_board_macaddr(&a, &b))
		{
			mac[0] = a >> 24;
			mac[1] = a >> 16;
			mac[2] = a >> 8;
			mac[3] = a;
			mac[4] = b >> 24;
			mac[5] = b >> 16;
		}
		else
		{
			memset(mac, 0, MAC_SIZE);
		}
	}
	
	if (IsAddress(mac))
	{
		PrintAddress("Ethernet", mac);
	}
	else
	{
		printf("Ethernet       : unknown\n");
		result = RETURN_WARN;
	}
	
	/* local-bd-address is stored with its last byte first */
	
	if (GetTreeAddress("bluetooth", "local-bd-address", address))
	{
		for (i = 0; i < MAC_SIZE; i++)
		{
			mac[i] = address[MAC_SIZE - 1 - i];
		}
		
		PrintAddress("Bluetooth", mac);
	}
	else
	{
		printf("Bluetooth      : unknown (not in the device tree)\n");
	}
	
	if (GetTreeAddress("wifi0", "local-mac-address", mac))
	{
		PrintAddress("WiFi", mac);
	}
	else if (why = GetWiFiAddress(mac))
	{
		printf("WiFi           : %s\n", why);
	}
	else
	{
		PrintAddress("WiFi", mac);
	}
	
	printf("\n");
	
	return (result);
}

/**********************************************************
 ** 
 ** GetPowerState()
 ** 
 **********************************************************/

ULONG GetPowerState(VOID)
{
	ULONG result = RETURN_WARN;
	
	PrintTitle("Raspberry Pi power information:");
	
	if (!MailboxBase)
	{
		mbox_init();
	}
	
	if (MailboxBase)
	{
		ULONG id, a, b;
		ULONG shown = 0;
		
		static STRPTR device[] = {
			"SD Card",  // 0x00
			"UART0",    // 0x01
			"UART1",    // 0x02
			"USB HCD",  // 0x03
			"I2C0",     // 0x04
			"I2C1",     // 0x05
			"I2C2",     // 0x06
			"SPI",      // 0x07
			"CCP2TX",   // 0x08
		};
		
		/* The ids above 8 have no name: there is nothing to say about them */
		
		for (id = 0; id < sizeof(device) / sizeof(device[0]); id++)
		{
			if (!mbox_get_power_state(id, &a, &b))
			{
				break;
			}

			if (1 - ((a >> 1) & 1)) // Exists ?
			{
				if (shown++ == 0)
				{
					printf("| %-2s | %-11s | %-7s | %-8s |\n",
						"Id",
						"Unit",
						"Powered",
						"Timing");   /* microseconds: the wait after powering the device on */

					printf("+%s+%s+%s+%s+\n",
						"----",
						"-------------",
						"---------",
						"----------");
				}

				printf("| %02ld | %-11s | %-7s | %5ld us |\n",
					id,
					device[id],
					(a & 1) ? "Yes" : "No",
					b);
			}
		}
		
		if (shown)
		{
			result = RETURN_OK;
		}
		else
		{
			printf("The firmware of this board does not report the power state of its devices.\n");
		}

		printf("\n");
	}
	
	return (result);
}

/**********************************************************
 ** 
 ** GetSerialNumber()
 ** 
 **********************************************************/

ULONG GetSerialNumber(VOID)
{
	ULONG result = RETURN_WARN;
	
	if (!MailboxBase)
	{
		mbox_init();
	}
	
	if (MailboxBase)
	{
		ULONG a, b;
		if (!mbox_get_board_serial(&a, &b))
		{
			return (result);
		}

		printf("%08lx%08lx\n", a, b);
		
		result = RETURN_OK;
	}
	
	return (result);
}

/**********************************************************
 ** 
 ** GetTemperature()
 ** 
 **********************************************************/

ULONG GetTemperature(VOID)
{
	ULONG result = RETURN_WARN;
	
	PrintTitle("Raspberry Pi temperature (celcius) information:");
	
	if (!MailboxBase)
	{
		mbox_init();
	}
	
	if (MailboxBase)
	{
		ULONG id;
		
		static STRPTR names[] = {
			"Core",     // 0x00 Core
			"Unknown"   // 0x01 Unknown
		};
		
		printf("| %-2s | %-11s | %-8s | %-8s |\n", 
			"Id",
			"Unit",
			"Measured",
			"Max safe");
		
		printf("+%s+%s+%s+%s+\n", 
			"----",
			"-------------",
			"----------",
			"----------");
		
		for (id = 0; id < 1; id++)
		{
			ULONG a, b;
			
			if (!mbox_get_temperature(id, &a, &b))
			{
				break;
			}

			a = (a + 50) / 100;
			b = (b + 50) / 100;
			
			printf("| %02ld | %-11s | %4ld.%ld C | %4ld.%ld C |\n", 
				id,                            // temp id
				id < 1 ? names[id] : names[1], // temp name
				a / 10, a % 10,                // temp
				b / 10, b % 10);               // temp max
		}
		
		printf("\n");
		
		result = RETURN_OK;
	}
	
	return (result);
}

/**********************************************************
 ** 
 ** GetVideoCoreGPU()
 ** 
 **********************************************************/

VOID GetVideoCoreGPU(VOID)
{
	APTR key, property;
	
	if (key = DT_OpenKey("/gpu"))
	{
		if (property = DT_FindProperty(key, "compatible"))
		{
			STRPTR p = (STRPTR)DT_GetPropValue(property);

			if (p)
			{
				printf("Compatible/GPU   : %s\n", p);
			}
		}
	}
}

/**********************************************************
 ** 
 ** GetVoltage()
 ** 
 **********************************************************/

ULONG GetVoltage(VOID)
{
	ULONG result = RETURN_WARN;
	
	PrintTitle("Raspberry Pi voltage (millivolts) information:");
	
	if (!MailboxBase)
	{
		mbox_init();
	}
	
	if (MailboxBase)
	{
		ULONG id, revision;
		
		static STRPTR names[] = { 
			"Reserved",    // 0x00 Reserved
			"Core",        // 0x01 Core
			"SD-Ram Ctrl", // 0x02 SDRam Controller
			"SD-Ram Phy",  // 0x03 SDRam P
			"SD-Ram I/O",  // 0x04 SDRam Input/Output
			"Unknown"      // 0x05 Unknown
		};
		
		/* Bit 31 of the revision code is "overvoltage NOT allowed" */

		if (mbox_get_board_revision(&revision))
		{
			printf("\033uNote\033n: over-voltage is %sallowed on your RPi.\n\n",
				((revision >> 31) & 1) ? "not " : "");
		}
		
		printf("| %-2s | %-11s | %-9s | %-9s | %-9s |\n",
			"Id",
			"Unit",
			"Measured",
			"Min/idle",
			"Maximum");   /* what the firmware answers: it ignores over_voltage */
		
		printf("+%s+%s+%s+%s+%s+\n", 
			"----",
			"-------------",
			"-----------",
			"-----------",
			"-----------");
		
		for (id = 1; id < 5; id++)
		{
			ULONG a, b, c;
			
			if (!mbox_get_voltage(id, &a, &b, &c))
			{
				break;
			}

			printf("| %02ld | %-11s | %4ld.%ld mV | %4ld.%ld mV | %4ld.%ld mV |\n", 
				id,                            // voltage id
				id < 5 ? names[id] : names[5], // voltage name
				a / 1000, (a % 1000) / 100,    // voltage
				b / 1000, (b % 1000) / 100,    // voltage min
				c / 1000, (c % 1000) / 100);   // voltage max
		}
		
		printf("\nThese are the firmware's figures: a measure can be outside Min and Maximum.\n\n");
		
		result = RETURN_OK;
	}
	
	return (result);
}

