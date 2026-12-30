#ifndef EMU68INFO_H
#define EMU68INFO_H

#include <exec/types.h>
#include <exec/execbase.h>

#ifndef AFB_68060
#define AFB_68060 (7)
#define AFF_68060 (1<<AFB_68060)
#endif

#ifndef AFB_68080
#define AFB_68080 (10)
#define AFF_68080 (1<<AFB_68080)
#endif

#define EMU68_VERSION_MAJOR (0x01)
#define EMU68_VERSION_MINOR (0x02)
#define EMU68_VERSION_PATCH (0x04)

ULONG GetBoard(VOID);
ULONG GetBoardId(VOID);
ULONG GetBoardRevision(VOID);
ULONG GetBootArgs(VOID);
ULONG GetChipset(VOID);
ULONG GetClockRate(VOID);
ULONG GetClockRates(VOID);
ULONG GetCmdLine(VOID);
ULONG GetCounters(VOID);
ULONG GetDebug(VOID);
ULONG GetDMAChannels(VOID);
ULONG GetFirmware(VOID);
ULONG GetGitHash(VOID);
ULONG GetIdString(VOID);
ULONG GetJIT(VOID);
ULONG GetMacAddress(VOID);
ULONG GetMacAddresses(VOID);
ULONG GetPowerState(VOID);
ULONG GetSerialNumber(VOID);
ULONG GetTemperature(VOID);
ULONG GetBootTime(VOID);
ULONG GetUpTime(VOID);
ULONG GetVariant(VOID);
ULONG GetEmu68Version(LONG * opts);
ULONG GetVoltage(VOID);
VOID  GetVideoCoreGPU(VOID);

#endif /* EMU68INFO_H */
