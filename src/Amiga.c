/********************************************************************
 * 
 * Amiga.c
 * 
 ********************************************************************/

#include <stdio.h>

#include <dos/dos.h>
#include <exec/exec.h>
#include <graphics/gfxbase.h>
#include <libraries/expansion.h>
#include <utility/utility.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/expansion.h>
#include <proto/graphics.h>
#include <proto/utility.h>

#include "Main.h"
#include "Core.h"
#include "Amiga.h"
#include "Board.h"
#include "Assembly.h"

/********************************************************************
 * 
 * Externs
 * 
 ********************************************************************/

extern struct ExecBase * SysBase;
/* Defined here so that libnix does not open graphics.library at startup: only AMIGA needs it */

struct GfxBase * GfxBase = NULL;

/********************************************************************
 * 
 * Defines
 * 
 ********************************************************************/

#ifndef AFB_68060
#define AFB_68060 (7)
#define AFF_68060 (1<<AFB_68060)
#endif

#ifndef AFB_68080
#define AFB_68080 (10)
#define AFF_68080 (1<<AFB_68080)
#endif

typedef enum {
	MODULE_DEVICE,
	MODULE_LIBRARY,
	MODULE_RESOURCE,
	MODULE_RESIDENT,
} MODULE_TYPE;

typedef struct {
	ULONG  type;
	STRPTR name;
	APTR   addr;
	ULONG  ver;
	ULONG  rev;
	STRPTR idString;
} Module;

#define MAXMODULES (19)

UBYTE sModules[128];

Module Modules[] = {
	{ MODULE_LIBRARY,  "68040.library"      , 0, 0, 0, 0 },
	{ MODULE_LIBRARY,  "bcmpcie.library"    , 0, 0, 0, 0 },
	{ MODULE_DEVICE,   "brcm-sdhc.device"   , 0, 0, 0, 0 },
	{ MODULE_DEVICE,   "brcm-emmc.device"   , 0, 0, 0, 0 },
	{ MODULE_RESOURCE, "devicetree.resource", 0, 0, 0, 0 },
	{ MODULE_LIBRARY,  "emu68hdmi.audio"    , 0, 0, 0, 0 },
	{ MODULE_DEVICE,   "genet.device"       , 0, 0, 0, 0 },
	{ MODULE_LIBRARY,  "gic400.library"     , 0, 0, 0, 0 },
	{ MODULE_LIBRARY,  "i2c.library"        , 0, 0, 0, 0 },
	{ MODULE_RESOURCE, "mailbox.resource"   , 0, 0, 0, 0 },
	{ MODULE_LIBRARY,  "minigl.library"     , 0, 0, 0, 0 },
	{ MODULE_DEVICE,   "nvme.device"        , 0, 0, 0, 0 },
	{ MODULE_LIBRARY,  "openpci.library"    , 0, 0, 0, 0 },
	{ MODULE_LIBRARY,  "powerpc.library"    , 0, 0, 0, 0 },
	{ MODULE_RESOURCE, "unicam.resource"    , 0, 0, 0, 0 },
	{ MODULE_LIBRARY,  "VideoCore.card"     , 0, 0, 0, 0 },
	{ MODULE_LIBRARY,  "warp.library"       , 0, 0, 0, 0 },
	{ MODULE_DEVICE,   "wifipi.device"      , 0, 0, 0, 0 },
	{ MODULE_DEVICE,   "xhci.device"        , 0, 0, 0, 0 },
};

/********************************************************************
 * 
 * GetAmigaCPU()
 * 
 ********************************************************************/

STATIC VOID GetAmigaCPU(VOID)
{
	APTR  oldSysStack;
	ULONG attn, cacr = 0, vbr = 0;
	ULONG cpu, fpu = 0;
	UBYTE cpuModel[16];
	UBYTE fpuModel[16];
	UBYTE cpuRate[128];
	UBYTE fpuRate[128];
	
	// Model
	
	StrCpy(cpuModel, "MC68000");
	StrCpy(fpuModel, "Absent");
	
	attn = SysBase->AttnFlags;
	
	if (attn & AFF_68010) StrCpy(cpuModel, "MC68010");
	if (attn & AFF_68020) StrCpy(cpuModel, "MC68020");
	if (attn & AFF_68030) StrCpy(cpuModel, "MC68030");
	if (attn & AFF_68040) StrCpy(cpuModel, "MC68040");
	if (attn & AFF_68060) StrCpy(cpuModel, "MC68060");
	if (attn & AFF_68080) StrCpy(cpuModel, "MC68080");
	if (attn & AFF_68881) StrCpy(fpuModel, "MC68881");
	if (attn & AFF_68882) StrCpy(fpuModel, "MC68882");
	if (attn & AFF_FPU40) StrCpy(fpuModel, "MC68040");
	
	// Frequency
	
	Forbid();
	
	cpu = GetCPURate();
	
	if ((attn & AFF_68881) || (attn & AFF_68882) || (attn & AFF_FPU40))
	{
		fpu = GetFPURate();
	}
	
	Permit();
	
	// CPU special purpose registers
	
	if (oldSysStack = SuperState())
	{
		cacr = GetCACR();
		vbr  = GetVBR();
		UserState(oldSysStack);
	}
	
	// Printout
	
	SPrintFrequency(cpuRate, cpu, FALSE);
	SPrintFrequency(fpuRate, fpu, FALSE);
	
	printf("CPU model      : %s @ %s (estimate)\n", cpuModel, cpuRate);
	printf("FPU model      : %s @ %s (estimate)\n", fpuModel, fpuRate);
	
	printf("CPU VBR        : 0x%08lx (Located in %s ram)\n", 
		vbr, vbr ? "Fast" : "Chip");
	
	/* 68040 and 68060: bit 15 enables the instruction cache, bit 31 the data cache */
	printf("CPU CACR       : 0x%08lx (ICache: %s) (DCache: %s)\n", 
		cacr, 
		cacr & (1UL << 15) ? "On" : "Off",
		cacr & (1UL << 31) ? "On" : "Off");
}

/********************************************************************
 * 
 * GetAmigaAkiko()
 * 
 ********************************************************************/

STATIC ULONG GetAmigaAkiko(VOID)
{
	UWORD id = *(volatile UWORD *)0xb80002;
	
	printf("Akiko Chip     : %s\n", 
		(id == 0xCAFE) ? "Detected" : "Not detected");
	
	if (id == 0xCAFE)
	{
		printf("Akiko C2P      : %s (0x%08lx)\n", 
			GfxBase->ChunkyToPlanarPtr ? 
			"Initialized" : "Uninitialized",
			(ULONG)GfxBase->ChunkyToPlanarPtr);
	}
	
	return (id);
}

/********************************************************************
 * 
 * GetAmigaAttn()
 * 
 ********************************************************************/

STATIC CONST_STRPTR AttnNames[16] = { 
	"010", "020", "030", "040", 
	"881", "882", "FPU40", "060", 
	"BIT8", "BIT9", "080", "BIT11", 
	"BIT12", "ADDR32", "MMU", "PRIVATE"
};

STATIC VOID GetAmigaAttn(VOID)
{
	ULONG i, j = 0;
	UWORD flags = SysBase->AttnFlags;
	
	fputs("AttnFlags      : ", stdout);
	
	for (i = 0; i < 16; i++)
	{
		if (flags & (1 << i))
		{
			if (j > 0)
			{
				fputs(", ", stdout);
			}
			
			fputs(AttnNames[i], stdout);
			j++;
		}
	}
	
	printf(" (0x%04lx)\n", (ULONG)flags);
}

/********************************************************************
 * 
 * GetAmigaChipRevBits()
 * 
 ********************************************************************/

STATIC CONST_STRPTR ChipRevBitsNames[] = {
	"AGNUS", "DENISE", 
	"ALICE", "LISA", 
	"MLISA"
};

STATIC VOID GetAmigaChipRevBits(VOID)
{
	ULONG i, j = 0;
	UBYTE flags = GfxBase->ChipRevBits0;
	
	fputs("Chipset-Bits   : ", stdout);
	
	for (i = 0; i < 5; i++)
	{
		if (flags & (1 << i))
		{
			if (j > 0)
			{
				fputs(", ", stdout);
			}
			
			fputs(ChipRevBitsNames[i], stdout);
			j++;
		}
	}
	
	printf(" (0x%02lx)\n", (ULONG)flags);
}

/********************************************************************
 * 
 * GetAmigaClocks()
 * 709379 for PAL
 * 715909 for NTSC
 * 
 ********************************************************************/

STATIC VOID GetAmigaClocks(VOID)
{
	ULONG eclk = SysBase->ex_EClockFrequency;
	
	printf("E-Clock        : %lu Hertz (%s)\n",
		eclk, (eclk == 709379) ? "PAL" : "NTSC");
	
	printf("Vertical-Blank : %lu Hertz\n",
		(ULONG)SysBase->VBlankFrequency);
	
	printf("Power-Supply   : %lu Hertz\n",
		(ULONG)SysBase->PowerSupplyFrequency);
}

/**********************************************************
 ** 
 ** GetAmigaDisplayFlags()
 ** 
 **********************************************************/

STATIC CONST_STRPTR DisplayFlagsNames[] = {
	"NTSC", "GENLOCK", 
	"PAL", "TODA_SAFE", 
	"REALLY_PAL", 
	"LPEN_SWAP_FRAMES"
};

STATIC VOID GetAmigaDisplayFlags(VOID)
{
	ULONG i, j = 0;
	UWORD flags = GfxBase->DisplayFlags;
	
	fputs("Display-Flags  : ", stdout);
	
	for (i = 0; i < 6; i++)
	{
		if (flags & (1 << i))
		{
			if (j > 0)
			{
				fputs(", ", stdout);
			}
			
			fputs(DisplayFlagsNames[i], stdout);
			j++;
		}
	}
	
	printf(" (0x%04lx)\n", (ULONG)flags);
}

/********************************************************************
 * 
 * GetAmigaChip()
 * 
 ********************************************************************/

STATIC VOID GetAmigaChip(VOID)
{
	STRPTR name;
	ULONG id = GetChipId();
	
	switch (id) {
	case 0x0000: name = "OCS PAL Agnus 8367 or 8371 (512K)"; break;
	case 0x0010: name = "OCS NTSC Agnus 8361 (256K) or 8370 (512K)"; break;
	case 0x0020: name = "ECS PAL Agnus 8372 (1MB)"; break;
	case 0x0021: name = "ECS PAL Agnus 8372 (2MB)"; break;
	case 0x0022: name = "AGA PAL Alice 8374 (2MB)"; break;
	case 0x0023: name = "AGA PAL Alice 8374 (2MB)"; break;
	case 0x0030: name = "ECS NTSC Agnus 8372 (1MB)"; break;
	case 0x0031: name = "ECS NTSC Agnus 8372 (2MB)"; break;
	case 0x0032: name = "AGA NTSC Alice 8374 (2MB)"; break;
	case 0x0033: name = "AGA NTSC Alice 8374 (2MB)"; break;
	default:     name = "Unknown"; break;
	}
	
	printf("Agnus/Alice    : %s (0x%02lx)\n", name, id);
}

/********************************************************************
 * 
 * GetAmigaDenise()
 * 
 ********************************************************************/

STATIC VOID GetAmigaDenise(VOID)
{
	STRPTR name;
	ULONG id = GetDeniseId();
	
	switch (id) {
	case 0x0000: name = "OCS Denise 8362"; break;
	case 0x0001: name = "ECS Denise 8373"; break;
	case 0x0002: name = "AGA Lisa 4203 A1200"; break;
	case 0x0003: name = "AGA Lisa 4203 A4000"; break;
	default:     name = "Unknown"; break;
	}
	
	printf("Denise/Lisa    : %s (0x%02lx)\n", name, id);
}

/********************************************************************
 * 
 * GetAmigaPaula()
 * 
 ********************************************************************/

STATIC VOID GetAmigaPaula(VOID)
{
	STRPTR name;
	UWORD id = GetPaulaId();
	
	switch (id) {
	case 0x0000: name = "Paula 8364"; break;
	case 0x0001: name = "Arne SAGA"; break;
	default:     name = "Unknown"; break;
	}
	
	printf("Audio Chip     : %s (0x%02lx)\n", name, (ULONG)id);
}

/********************************************************************
 * 
 * GetAmigaMemory()
 * 
 ********************************************************************/

STATIC VOID GetAmigaMemory(VOID)
{
	ULONG total;
	STATIC UBYTE scratch[32];
	
	total = AvailMem(MEMF_TOTAL | MEMF_CHIP);
	SPrintSize(scratch, total, FALSE);
	printf("Chip memory    : %s\n", scratch);
	
	total = AvailMem(MEMF_TOTAL | MEMF_FAST);
	SPrintSize(scratch, total, FALSE);
	printf("Other memory   : %s\n", scratch);
}

/********************************************************************
 * 
 * GetMemList()
 * 
 ********************************************************************/

/* What GetMemList prints of a memory header */

#define MAXMEMHEADERS (64)

typedef struct {
	ULONG  addr;
	STRPTR name;
	LONG   pri;
	ULONG  lower;
	ULONG  upper;
	ULONG  attrs;
} MemSnap;

ULONG GetMemList(VOID)
{
	struct MemHeader * mh;
	STATIC UBYTE scratch[128] = { 0 };
	STATIC MemSnap snap[MAXMEMHEADERS];
	ULONG i;
	ULONG count = 0;
	
	fputs("\n" ANSI_B "AmigaOS Exec memory list:" ANSI_N "\n\n", stdout);
	
	printf("| %-9s | %-19s | %4s | %-9s | %-9s | %-5s | %10s |\n", 
		"Address",
		"Name",
		"Pri",
		"Lower",
		"Upper",
		"Attrs",
		"Size");
	
	printf("+%s+%s+%s+%s+%s+%s+%s+\n", 
		"-----------",
		"---------------------",
		"------",
		"-----------",
		"-----------",
		"-------",
		"------------");
	
	/* The list changes when anybody adds a region: copy it under Forbid, print after Permit */

	Forbid();

	for (
		mh = (struct MemHeader *)((struct List *)(&SysBase->MemList))->lh_Head;
		((struct Node *)mh)->ln_Succ && count < MAXMEMHEADERS;
		mh = (struct MemHeader *)((struct Node *)mh)->ln_Succ)
	{
		snap[count].addr  = (ULONG)mh;
		snap[count].name  = mh->mh_Node.ln_Name;
		snap[count].pri   = (LONG)mh->mh_Node.ln_Pri;
		snap[count].lower = (ULONG)mh->mh_Lower - 32;
		snap[count].upper = (ULONG)mh->mh_Upper - 1;
		snap[count].attrs = (ULONG)mh->mh_Attributes;
		count++;
	}

	Permit();

	for (i = 0; i < count; i++)
	{
		SPrintSize(scratch, snap[i].upper + 1 - snap[i].lower, TRUE);

		printf("| $%08lx | %-19.19s | %4ld | $%08lx | $%08lx | $%04lx | %10s |\n",
			snap[i].addr,
			snap[i].name,
			snap[i].pri,
			snap[i].lower,
			snap[i].upper,
			snap[i].attrs,
			scratch);
	}
	
	fputs("\n", stdout);
	
	return (RETURN_OK);
}

/********************************************************************
 * 
 * GetAmiga()
 * 
 ********************************************************************/

ULONG GetAmiga(VOID)
{
	fputs("\n" ANSI_B "Amiga hardware information:" ANSI_N "\n\n", stdout);
	
	if (!(GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 0)))
	{
		printf("Cant open graphics.library!\n");
		
		return (RETURN_FAIL);
	}
	
	GetAmigaCPU();
	GetAmigaAttn();
	GetAmigaClocks();
	if (HasChipset())
	{
		GetAmigaChip();
		GetAmigaDenise();
		GetAmigaChipRevBits();
		GetAmigaDisplayFlags();
		GetAmigaPaula();
		GetAmigaAkiko();
	}
	else
	{
		printf("Chipset        : none (Emu68 without PiStorm)\n");
		GetAmigaDisplayFlags();
	}

	GetAmigaMemory();
	
	CloseLibrary((struct Library *)GfxBase);
	GfxBase = NULL;

	fputs("\n", stdout);
	
	return (RETURN_OK);
}

/********************************************************************
 * 
 * Modules_IdString()
 * 
 ********************************************************************/

STATIC STRPTR Modules_IdString(STRPTR idString)
{
	UBYTE * src = idString;
	UBYTE * dst = sModules;
	UBYTE * str = sModules;

	/* No id string is an empty description (the module is there), a long one is clipped */

	while (src && *src && dst < sModules + sizeof(sModules) - 1)
	{
		if (*src != 0x0A && *src != 0x0D)
		{
			*dst++ = *src;
		}

		src++;
	}

	*dst = 0;

	/* Skip the "$VER:" tag and the blanks after it */

	if (sModules[0] == '$' && sModules[1] == 'V' && sModules[2] == 'E' &&
		sModules[3] == 'R' && sModules[4] == ':')
	{
		str = sModules + 5;

		while (*str == ' ')
		{
			str++;
		}
	}

	return (str);
}

/********************************************************************
 * 
 * Modules_GetLibrary()
 * 
 ********************************************************************/

STATIC VOID Modules_GetLibrary(Module * module, struct List * list)
{
	struct Node * node;

	/* The list can change under our feet: find the module and copy what we print in one go */

	Forbid();

	if (node = FindName(list, module->name))
	{
		struct Library * lib = (struct Library *)node;

		module->addr     = lib;
		module->ver      = lib->lib_Version;
		module->rev      = lib->lib_Revision;
		module->idString = Modules_IdString(lib->lib_IdString);
	}

	Permit();
}

/********************************************************************
 * 
 * Modules_GetResident()
 * 
 ********************************************************************/

STATIC VOID Modules_GetResident(Module * module)
{
	struct Resident * res;
	
	if (res = FindResident(module->name))
	{
		module->addr = res;
		module->ver  = res->rt_Version;
		module->rev  = 0;
	}
}

/********************************************************************
 * 
 * GetExpansion()
 * 
 ********************************************************************/

ULONG GetExpansion(VOID)
{
	ULONG result = RETURN_WARN;
	
	fputs("\n" ANSI_B "System expansion list:" ANSI_N "\n\n", stdout);
	
	if (ExpansionBase = (struct ExpansionBase *)OpenLibrary(EXPANSIONNAME, 0L))
	{
		struct ConfigDev * cd = NULL;
		ULONG boards = 0;
		
		while (cd = FindConfigDev(cd, -1, -1))
		{
			/* STATIC: a CLI task has 4096 bytes of stack by default, 1 KB of it is too much for four strings */

			STATIC UBYTE boardManu[256];
			STATIC UBYTE boardName[256];
			STATIC UBYTE boardSize[256];
			STATIC UBYTE boardType[256];
			
			StrCpy(boardManu, "Unknown");
			StrCpy(boardName, "Unknown");
			StrCpy(boardSize, "Unknown");
			StrCpy(boardType, "Unknown");
			
			if (boards++ == 0)
			{
				printf("| %-9s | %-4s | %-6s | %-4s | %-16s | %-34s | %10s |\n", 
					"Address",
					"Type",
					"MID",
					"PID",
					"Manufacturer",
					"Product description",
					"Size");
				
				printf("+%s+%s+%s+%s+%s+%s+%s+\n", 
					"-----------",
					"------",
					"--------",
					"------",
					"------------------",
					"------------------------------------",
					"------------");
			}
			
			if (cd->cd_Rom.er_Manufacturer == EMU68_MANUFACTURER)
			{
				StrCpy(boardManu, "Michal Schulz");
				
				switch(cd->cd_Rom.er_Product)
				{
				case EMU68_PRODUCT_SUPPORT:
					StrCpy(boardName, "Zorro3 Emu68 Support");
					break;
				case EMU68_PRODUCT_RAM:
					StrCpy(boardName, "Zorro2 Emu68 RAM expansion");
					break;
				case EMU68_PRODUCT_ROM:
					StrCpy(boardName, "Zorro3 Emu68 ROM expansion");
					break;
				case EMU68_PRODUCT_DEVICETREE:
					StrCpy(boardName, "Zorro3 Emu68 Device Tree");
					break;
				case EMU68_PRODUCT_SDHC:
					StrCpy(boardName, "Zorro3 Emu68 SDHC controller");
					break;
				case EMU68_PRODUCT_EMMC:
					StrCpy(boardName, "Zorro3 Emu68 EMMC controller");
					break;
				case EMU68_PRODUCT_UNICAM:
					StrCpy(boardName, "Zorro3 Emu68 Unicam controller");
					break;
				}
			}
			
			if ((cd->cd_Rom.er_Type & ERT_ZORROII) == ERT_ZORROII)
			{
				StrCpy(boardType, "Z2");
			}
			
			if ((cd->cd_Rom.er_Type & ERT_ZORROII) == ERT_ZORROIII)
			{
				StrCpy(boardType, "Z3");
			}
			
			SPrintSize(boardSize, cd->cd_BoardSize, TRUE);
			
			printf("| $%08lx | %-4s | 0x%04lx | 0x%02lx | %-16s | %-34s | %-10s |\n",
				(ULONG)cd->cd_BoardAddr,
				boardType,
				(ULONG)cd->cd_Rom.er_Manufacturer,
				(ULONG)cd->cd_Rom.er_Product,
				boardManu,
				boardName,
				boardSize);
		}
		
		if (!boards)
		{
			printf("No expansion board.\n");
		}
		
		CloseLibrary((struct Library *)ExpansionBase);
		
		result = RETURN_OK;
	}
	
	fputs("\n", stdout);
	
	return (result);
}

/********************************************************************
 * 
 * GetModules()
 * 
 ********************************************************************/

ULONG GetModules(VOID)
{
	ULONG i;
	ULONG count = MAXMODULES;
	
	fputs("\n" ANSI_B "Emu68 modules information:" ANSI_N "\n\n", stdout);
	
	printf("| %-9s | %-20s | %-3s | %-4s | %-32s\n", 
		"Address",
		"Module",
		"Ver",
		"Rev.",
		"Description");
	
	printf("+%s+%s+%s+%s+%s\n", 
		"-----------",
		"----------------------",
		"-----",
		"------",
		"--------------------------------------");
	
	for (i = 0; i < count; i++)
	{
		Module module = Modules[i];
		
		switch (module.type)
		{
		case MODULE_DEVICE:
			Modules_GetLibrary(&module, &SysBase->DeviceList);
			break;
		
		case MODULE_LIBRARY:
			Modules_GetLibrary(&module, &SysBase->LibList);
			break;
		
		case MODULE_RESOURCE:
			Modules_GetLibrary(&module, &SysBase->ResourceList);
			break;
		
		case MODULE_RESIDENT:
			Modules_GetResident(&module);
			break;
		}
		
		if (module.idString)
		{
			printf("| $%08lx | %-20s | %3ld | %4ld | %s\n", 
				(ULONG)module.addr, 
				module.name, 
				module.ver, 
				module.rev, 
				module.idString
			);
		}
		else
		{
			printf("| --------- | %-20s |   - |    - | not loaded\n", module.name);
		}
	}
	
	printf("\n");
	
	return (RETURN_OK);
}

/********************************************************************
 * 
 * End of file
 * 
 ********************************************************************/
