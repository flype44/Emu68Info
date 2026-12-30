/********************************************************************
 * 
 * Core.c
 * 
 ********************************************************************/

#include <stdio.h>

#include <dos/dos.h>
#include <exec/exec.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/utility.h>

#include "Core.h"

/********************************************************************
 * 
 * SPrintSize()
 * 
 ********************************************************************/

VOID SPrintSize(UBYTE * buf, ULONG size, BOOL align)
{
	STATIC CONST_STRPTR units[] = { "B", "KB", "MB", "GB", "TB" };
	ULONG i = 0;
	ULONG decimal = 0;

	if (buf != NULL)
	{
		while (size >= 1024 && i < 4)
		{
			decimal = size & 1023;
			size >>= 10;
			i++;
		}

		if (i == 0)
		{
			snprintf(buf, 32,
				align ? "%4lu B" : "%lu B", size);
		}
		else
		{
			decimal = (decimal * 100) / 1024;

			snprintf(buf, 32,
				align ? "%4lu.%02lu %s" : "%lu.%02lu %s", 
				size, decimal, units[i]);
		}
	}
}

/********************************************************************
 * 
 * SPrintFrequency()
 * 
 ********************************************************************/

VOID SPrintFrequency(UBYTE *buf, ULONG value, BOOL align)
{
	STATIC CONST_STRPTR units[] = { "Hz", "KHz", "MHz", "GHz", "THz" };
	ULONG i = 0;
	ULONG decimal = 0;

	if (buf != NULL)
	{
		while (value >= 1000 && i < 4)
		{
			decimal = value % 1000;
			value /= 1000;
			i++;
		}

		if (i == 0)
		{
			snprintf(buf, 32,
				align ? "%5lu %3s" : "%lu %3s",
				value, units[i]);
		}
		else
		{
			decimal /= 100;

			snprintf(buf, 32,
				align ? "%3lu.%lu %3s" : "%lu.%lu %3s",
				value, decimal, units[i]);
		}
	}
}
