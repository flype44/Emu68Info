#ifndef _MAILBOX_H
#define _MAILBOX_H

/**********************************************************
 ** 
 ** Includes
 ** 
 **********************************************************/

#include <exec/exec.h>
#include <exec/types.h>

/**********************************************************
 ** 
 ** Defines
 ** 
 **********************************************************/

/* VideoCore mailbox property tags (read only: this tool never writes) */

#define TAG_GET_ALPHA_MODE       (0x00040007)
#define TAG_GET_ARM_MEMORY       (0x00010005)
#define TAG_GET_BOARD_MACADDR    (0x00010003)
#define TAG_GET_BOARD_MODEL      (0x00010001)
#define TAG_GET_BOARD_REVISION   (0x00010002)
#define TAG_GET_BOARD_SERIAL     (0x00010004)
#define TAG_GET_CLOCKRATE_MAX    (0x00030004)
#define TAG_GET_CLOCKRATE_MIN    (0x00030007)
#define TAG_GET_CLOCK_RATE       (0x00030002)
#define TAG_GET_CLOCK_RATE_M     (0x00030047)
#define TAG_GET_CLOCK_STATE      (0x00030001)
#define TAG_GET_COMMAND_LINE     (0x00050001)
#define TAG_GET_DEPTH            (0x00040005)
#define TAG_GET_DMA_CHANNELS     (0x00060001)
#define TAG_GET_FIRMWARE_REV     (0x00000001)
#define TAG_GET_LED_STATUS       (0x00030041)
#define TAG_GET_PHYSICAL_SIZE    (0x00040003)
#define TAG_GET_PITCH            (0x00040008)
#define TAG_GET_PIXEL_ORDER      (0x00040006)
#define TAG_GET_POWER_STATE      (0x00020001)
#define TAG_GET_POWER_TIMING     (0x00020002)
#define TAG_GET_TEMPERATURE      (0x00030006)
#define TAG_GET_TEMPERATURE_MAX  (0x0003000a)
#define TAG_GET_VC_MEMORY        (0x00010006)
#define TAG_GET_VIRTUAL_SIZE     (0x00040004)
#define TAG_GET_VOLTAGE          (0x00030003)
#define TAG_GET_VOLTAGE_MAX      (0x00030005)
#define TAG_GET_VOLTAGE_MIN      (0x00030008)

/* voltage id of mbox_get_voltage() */

#define VOLTAGE_ID_CORE         (0x00000001)

/* LED pins of the Raspberry Pi 4 */

#define LED_PIN_STATUS          (42)
#define LED_PIN_POWER           (130)

/**********************************************************
 ** 
 ** Globals
 ** 
 **********************************************************/

/* m68k address of the mailbox registers, NULL until mbox_init() found it */

extern APTR MailBox;

/**********************************************************
 ** 
 ** Prototypes
 ** 
 **********************************************************/

BOOL mbox_init(void);
BOOL mbox_failed(void);
BOOL mbox_not_found(void);
void mbox_exit(void);

BOOL mbox_get_frame_buffer(
	ULONG *pw,        /* physical width */
	ULONG *ph,        /* physical height */
	ULONG *vw,        /* virtual width */
	ULONG *vh,        /* virtual height */
	ULONG *de,        /* depth */
	ULONG *po,        /* pixel order */
	ULONG *am,        /* alpha mode */
	ULONG *pi);       /* pitch */

BOOL mbox_get_board_macaddr(ULONG *a, ULONG *b);
BOOL mbox_get_board_revision(ULONG *a);
BOOL mbox_get_board_serial(ULONG *a, ULONG *b);
BOOL mbox_get_clock_rate(ULONG id, ULONG *a, ULONG *b, ULONG *c, ULONG *d);
BOOL mbox_get_clock_state(ULONG id, ULONG *a);
BOOL mbox_get_command_line(STRPTR *a);
BOOL mbox_get_dma_channels(ULONG *a);
BOOL mbox_get_firmware_revision(ULONG *a);
BOOL mbox_get_led_status(ULONG id, ULONG *a);
BOOL mbox_get_memory(ULONG *a, ULONG *b, ULONG *c,ULONG *d);
BOOL mbox_get_power_state(ULONG id, ULONG *a, ULONG *b);
BOOL mbox_get_temperature(ULONG id, ULONG *a, ULONG *b);
BOOL mbox_get_voltage(ULONG id, ULONG *a, ULONG *b, ULONG *c);

#endif /* _MAILBOX_H */
