#ifndef CORE_H
#define CORE_H

#include <exec/types.h>

#define ANSI_B "\033b"
#define ANSI_N "\033n"
#define ANSI_U "\033u"

VOID SPrintSize(UBYTE * buf, ULONG value, BOOL align);
VOID SPrintFrequency(UBYTE * buf, ULONG value, BOOL align);

#endif /* CORE_H */
