/********************************************************************
 * 
 * Program:  Emu68Info
 * Purpose:  AmigaOS CLI tool for PiStorm/Emu68 1.1+
 * Author:   Philippe CARPENTIER
 * Target:   AmigaOS 3.x
 * Compiler: bebbo's m68k-amigaos-gcc 6.5
 *
 ********************************************************************/

#include <stdio.h>

#include <dos/dos.h>
#include <exec/exec.h>
#include <graphics/gfxbase.h>
#include <utility/utility.h>
#include <resources/devicetree.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/devicetree.h>
#include <proto/utility.h>

#include "Main.h"
#include "Core.h"
#include "Amiga.h"
#include "Board.h"
#include "Assembly.h"
#include "DeviceTree.h"
#include "MailBox.h"
#include "Emu68Info.h"
#include "PowerPC.h"

/********************************************************************
 * 
 * Defines
 * 
 ********************************************************************/

#define TEMPLATE "\
HELP/S,\
AMIGA/S,\
BOARD/S,\
BOARDID/S,\
BOARDNAME/S,\
BOARDREVISION/S,\
BOOTARGS/S,\
CHIPID/S,\
CHIPSET/S,\
CLOCKRATE/S,\
CLOCKRATES/S,\
CMDLINE/S,\
COUNTERS/S,\
CPU/S,\
DEBUG/S,\
DENISEID/S,\
DETECT/S,\
DMA/S,\
EXPANSION/S,\
GITHASH/S,\
IDSTRING/S,\
JIT/S,\
MACADDRESS/S,\
MACADDRESSES/S,\
MAJOR/S,\
MEMLIST/S,\
MINOR/S,\
MODULES/S,\
PATCH/S,\
POWERSTATE/S,\
PPC=POWERPC/S,\
SERIALNUMBER/S,\
TEMPERATURE/S,\
UPTIME/S,\
VARIANT/S,\
VERSION/S,\
VOLTAGE/S\
"



/********************************************************************
 * 
 * Globals
 * 
 ********************************************************************/

APTR DeviceTreeBase = NULL;

extern struct ExecBase   * SysBase;
extern struct DosLibrary * DOSBase;
extern struct GfxBase    * GfxBase;

struct ExpansionBase * ExpansionBase = NULL;

const char verstring[] = APP_VERSTRING;

/********************************************************************
 * 
 * Usage()
 * 
 ********************************************************************/

STATIC ULONG Usage(VOID)
{
	printf("\n" ANSI_B "%s" ANSI_N "\n\n", verstring + 6);
	
	fputs(
	"HELP               : Get this help\n"
	"AMIGA              : Get System Amiga information\n"
	"BOARD              : Get RPi    Board information\n"
	"BOARDID            : Get RPi    Board identifier ($RC)\n"
	"BOARDNAME          : Get RPi    Board Name\n"
	"BOARDREVISION      : Get RPi    Board Revision\n"
	"BOOTARGS           : Get RPi    Boot-Args\n"
	"CHIPID             : Get Amiga  Agnus/Alice ID ($RC)\n"
	"CHIPSET            : Get RPi    Chipset\n"
	"CLOCKRATE          : Get RPi    ARM clock rate in MHz ($RC)\n"
	"CLOCKRATES         : Get RPi    Clock rates\n"
	"CMDLINE            : Get RPi    Firmware command line\n"
	"COUNTERS           : Get Emu68  Counters information\n"
	"CPU                : Get RPi    CPU model\n"
	"DEBUG              : Get Emu68  Debug information\n"
	"DENISEID           : Get Amiga  Denise/Lisa ID ($RC)\n"
	"DETECT             : Get Emu68  Detection ($RC)\n"
	"DMA                : Get RPi    DMA information\n"
	"EXPANSION          : Get System Expansion list\n"
	"GITHASH            : Get Emu68  Git Hash\n"
	"IDSTRING           : Get Emu68  IdString\n"
	"JIT                : Get Emu68  JIT information\n"
	"MACADDRESS         : Get RPi    MAC address\n"
	"MACADDRESSES       : Get RPi    Ethernet, Bluetooth and WiFi addresses\n"
	"MAJOR              : Get Emu68  Major version (MAJOR.MINOR.PATCH)\n"
	"MEMLIST            : Get System Memory list\n"
	"MINOR              : Get Emu68  Minor version (MAJOR.MINOR.PATCH)\n"
	"MODULES            : Get System Module information\n"
	"PATCH              : Get Emu68  Patch version (MAJOR.MINOR.PATCH)\n"
	"POWERSTATE         : Get RPi    Power information\n"
	"PPC=POWERPC        : Get PowerPC information (calls the PowerPC)\n"
	"SERIALNUMBER       : Get RPi    Serial-Number\n"
	"TEMPERATURE        : Get RPi    Temperature information\n"
	"UPTIME             : Get RPi    UpTime ($RC)\n"
	"VARIANT            : Get Emu68  Variant (Host board)\n"
	"VERSION            : Get Emu68  Version (MAJOR.MINOR.PATCH)\n"
	"VOLTAGE            : Get RPi    Voltage information\n", stdout);
	
	return (RETURN_OK);
}

/********************************************************************
 *
 * NoChipset()
 *
 * CHIPID and DENISEID without custom chips: WARN, which is no chip ID
 *
 ********************************************************************/

STATIC ULONG NoChipset(VOID)
{
	printf("No custom chipset on this machine.\n");

	return (RETURN_WARN);
}

/********************************************************************
 *
 * NeedsDeviceTree()
 *
 * The options that read nothing from devicetree.resource (and so
 * work on a machine without Emu68, DETECT first of all)
 *
 ********************************************************************/

STATIC BOOL NeedsDeviceTree(LONG * opts)
{
	ULONG i;

	for (i = 0; i < OPT_COUNT; i++)
	{
		if (opts[i] &&
			i != OPT_CHIPID    &&
			i != OPT_DENISEID  &&
			i != OPT_DETECT    &&
			i != OPT_EXPANSION &&
			i != OPT_MEMLIST   &&
			i != OPT_MODULES)
		{
			return (TRUE);
		}
	}

	return (FALSE);
}

/********************************************************************
 *
 * Entry point
 *
 ********************************************************************/

int main(int argc, char ** argv)
{
	ULONG result = RETURN_FAIL;
	
	LONG opts[OPT_COUNT];
	struct RDArgs * rdargs;
	
	MemSet((STRPTR)opts, 0, sizeof(opts));
	
	(void)argv;
	
	if (argc <= 1)
	{
		Usage();
		return RETURN_OK;
	}
	
	if (!(rdargs = (struct RDArgs *)ReadArgs(TEMPLATE, opts, NULL)))
	{
		printf("Invalid arguments.\n\n");
		Usage();
		return RETURN_FAIL;
	}
	
	if (opts[OPT_HELP])
	{
		Usage();
		result = RETURN_OK;
	}
	else if (NeedsDeviceTree(opts) && !(DeviceTreeBase = (APTR)OpenResource(DEVICETREENAME)))
	{
		printf("Cant open " DEVICETREENAME "!\n");
	}
	else
	{
		if (opts[OPT_BOARD        ]) result = GetBoard();
		if (opts[OPT_BOARDID      ]) result = GetBoardId();
		if (opts[OPT_BOARDREVISION]) result = GetBoardRevision();
		if (opts[OPT_BOOTARGS     ]) result = GetBootArgs();
		if (opts[OPT_CHIPID       ]) result = HasChipset() ? GetChipId() : NoChipset();
		if (opts[OPT_CHIPSET      ]) result = GetChipset();
		if (opts[OPT_CLOCKRATE    ]) result = GetClockRate();
		if (opts[OPT_CLOCKRATES   ]) result = GetClockRates();
		if (opts[OPT_CMDLINE      ]) result = GetCmdLine();
		if (opts[OPT_COUNTERS     ]) result = GetCounters();
		if (opts[OPT_DEBUG        ]) result = GetDebug();
		if (opts[OPT_DENISEID     ]) result = HasChipset() ? GetDeniseId() : NoChipset();
		if (opts[OPT_DMA          ]) result = GetDMAChannels();
		if (opts[OPT_GITHASH      ]) result = GetGitHash();
		if (opts[OPT_IDSTRING     ]) result = GetIdString();
		if (opts[OPT_JIT          ]) result = GetJIT();
		if (opts[OPT_MACADDRESS   ]) result = GetMacAddress();
		if (opts[OPT_MACADDRESSES ]) result = GetMacAddresses();
		if (opts[OPT_POWERSTATE   ]) result = GetPowerState();
		if (opts[OPT_PPC          ]) result = GetPowerPC();
		if (opts[OPT_SERIALNUMBER ]) result = GetSerialNumber();
		if (opts[OPT_TEMPERATURE  ]) result = GetTemperature();
		if (opts[OPT_UPTIME       ]) result = GetBootTime();
		if (opts[OPT_VARIANT      ]) result = GetVariant();
		if (opts[OPT_VOLTAGE      ]) result = GetVoltage();

		if (opts[OPT_DETECT       ]) result = DetectBoard();
		if (opts[OPT_AMIGA        ]) result = GetAmiga();
		if (opts[OPT_CPU          ]) result = GetBoardCPU();
		if (opts[OPT_BOARDNAME    ]) result = GetBoardName();
		if (opts[OPT_EXPANSION    ]) result = GetExpansion();
		if (opts[OPT_MEMLIST      ]) result = GetMemList();
		if (opts[OPT_MODULES      ]) result = GetModules();
		
		if (opts[OPT_MAJOR] || opts[OPT_MINOR] || opts[OPT_PATCH] || opts[OPT_VERSION])
		{
			result = GetEmu68Version(opts);
		}

		if (mbox_failed() && result < RETURN_ERROR)
		{
			result = RETURN_ERROR;
		}
		else if (mbox_not_found() && result < RETURN_WARN)
		{
			result = RETURN_WARN;
		}
	}


	FreeArgs(rdargs);
	
	return (result);
}

/********************************************************************
 * 
 * End of file
 * 
 ********************************************************************/
