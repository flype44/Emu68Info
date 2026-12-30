#ifndef BOARD_H
#define BOARD_H

#include <exec/types.h>

#define EMU68_MANUFACTURER       (0x6d73)
#define EMU68_PRODUCT_SUPPORT    (0x01)
#define EMU68_PRODUCT_ROM        (0x02)
#define EMU68_PRODUCT_RAM        (0x10)
#define EMU68_PRODUCT_DEVICETREE (0x21)
#define EMU68_PRODUCT_SDHC       (0x22)
#define EMU68_PRODUCT_EMMC       (0x24)
#define EMU68_PRODUCT_UNICAM     (0x70)

ULONG DetectBoard(VOID);
BOOL  HasChipset(VOID);
BOOL  HasChipset(VOID);
ULONG GetBoardCPU(VOID);
ULONG GetBoardName(VOID);

#endif /* BOARD_H */
