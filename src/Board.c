/********************************************************************
 * 
 * Board.c
 * 
 ********************************************************************/

#include <stdio.h>
#include <string.h>

#include <dos/dos.h>
#include <exec/exec.h>
#include <libraries/expansion.h>
#include <utility/utility.h>
#include <resources/devicetree.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/devicetree.h>
#include <proto/expansion.h>
#include <proto/utility.h>

#include "Main.h"
#include "Core.h"
#include "Amiga.h"
#include "Board.h"
#include "Assembly.h"
#include "DeviceTree.h"

extern APTR DeviceTreeBase;

/**********************************************************
 **
 ** HasChipset()
 **
 ** FALSE on Emu68 without PiStorm (variant "none"): there is
 ** no Amiga behind it, the chip registers mean nothing
 **
 **********************************************************/

BOOL HasChipset(VOID)
{
	STATIC UBYTE variant[PROPSTR_SIZE];

	if ((DeviceTreeBase = (APTR)OpenResource(DEVICETREENAME)) &&
		GetPropStr(variant, "/emu68", "variant"))
	{
		return (strcmp(variant, "none") != 0);
	}

	return (TRUE);
}

/**********************************************************
 ** 
 ** DetectBoard()
 ** 
 **********************************************************/

ULONG DetectBoard(VOID)
{
	ULONG result = RETURN_FAIL;

	/* The DeviceTree of Emu68 first: without PiStorm there may be no Emu68 ROM board */

	if ((DeviceTreeBase = (APTR)OpenResource(DEVICETREENAME)) && DT_OpenKey("/emu68"))
	{
		return (RETURN_OK);
	}

	if (ExpansionBase = (struct ExpansionBase *)OpenLibrary(EXPANSIONNAME, 0L))
	{
		struct ConfigDev * cd;
		cd = FindConfigDev(NULL, EMU68_MANUFACTURER, -1);
		result = (cd == NULL) ? RETURN_WARN : RETURN_OK;
		CloseLibrary((struct Library *)ExpansionBase);
	}
	
	return (result);
}

/********************************************************************
 * 
 * GetBoardCPU
 * 
 ********************************************************************/

ULONG GetBoardCPU(VOID)
{
	CONST_APTR value;
	APTR key, property;
	
	if (key = DT_OpenKey("/cpus/cpu@0"))
	{
		if (property = DT_FindProperty(key, "compatible"))
		{
			if (value = DT_GetPropValue(property))
			{
				fputs(value, stdout);
				fputs("\n", stdout);
			}
		}
	}
	
	return (RETURN_OK);
}

/********************************************************************
 * 
 * GetBoardName
 * 
 ********************************************************************/

ULONG GetBoardName(VOID)
{
	CONST_APTR value;
	APTR key, property;
	
	if (key = DT_OpenKey("/"))
	{
		if (property = DT_FindProperty(key, "model"))
		{
			if (value = DT_GetPropValue(property))
			{
				fputs(value, stdout);
				fputs("\n", stdout);
			}
		}
	}
	
	return (RETURN_OK);
}

/********************************************************************
 * 
 * End of file
 * 
 ********************************************************************/
