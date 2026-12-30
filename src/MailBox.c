/**********************************************************
 ** 
 ** MailBox Helper functions
 ** 
 ** The requests to the VideoCore go through
 ** mailbox.resource (in the Emu68 ROM), which serialises
 ** them with those of the other programs.
 ** 
 **********************************************************/

#include <stdio.h>
#include <string.h>

#include <exec/types.h>
#include <exec/execbase.h>

#include <dos/dos.h>
#include <dos/dosextens.h>

#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/devicetree.h>
#include <proto/mailbox.h>

#include "Assembly.h"
#include "DeviceTree.h"
#include "MailBox.h"

/**********************************************************
 ** 
 ** DEFINES
 ** 
 **********************************************************/

#define MBOX_SIZE(x)   ((2+(x)+1)*4)
#define MBOX_REQUEST() (mbox_message)
#define MBOX_SEND()    mbox_call(m)

/* What MB_RawCommand() leaves in the first word when the firmware did not answer */

#define MBOX_FAILED    (0xFFFFFFFFUL)

/**********************************************************
 ** 
 ** GLOBALS
 ** 
 **********************************************************/

APTR MailboxBase = NULL;

/* The messages, in the byte order of the CPU: the resource has its own buffer for the
   VideoCore, swaps them into it and swaps the answer back. The largest one is the
   command line: 1024 bytes of string */

STATIC ULONG mbox_message[2 + 3 + 1024/4 + 1];

STATIC BOOL mbox_dead = FALSE;
STATIC BOOL mbox_absent = FALSE;

extern APTR DeviceTreeBase;

/**********************************************************
 ** 
 ** mbox_init()
 ** 
 **********************************************************/

BOOL mbox_init(void)
{
	if (MailboxBase == NULL && !mbox_absent)
	{
		MailboxBase = OpenResource("mailbox.resource");

		if (MailboxBase == NULL)
		{
			fprintf(stderr, "No mailbox.resource (it is part of the Emu68 ROM): no access to the VideoCore.\n");
			mbox_absent = TRUE;
		}
	}

	return (MailboxBase != NULL);
}

/**********************************************************
 ** 
 ** mbox_failed()
 ** 
 ** TRUE when the mailbox did not answer during this run
 ** 
 **********************************************************/

BOOL mbox_failed(void)
{
	return (mbox_dead);
}

/**********************************************************
 **
 ** mbox_not_found()
 **
 ** TRUE when this machine has no mailbox.resource
 **
 **********************************************************/

BOOL mbox_not_found(void)
{
	return (mbox_absent);
}

/**********************************************************
 **
 ** mbox_answered()
 **
 ** TRUE when the firmware understood the first tag of the
 ** message m: the code of the message is 0x80000000
 ** (success) and bit 31 of the code of the tag is set. A
 ** tag the firmware does not support comes back with its
 ** buffer untouched, which would read as a value of 0.
 ** The other tags of a message are not checked: they keep
 ** the 0 the request left in their buffer.
 **
 **********************************************************/

#define MBOX_RESPONSE_OK  (0x80000000UL)

STATIC BOOL mbox_answered(ULONG * m)
{
	ULONG code = m[1];
	ULONG tag  = m[2];

	if (code != MBOX_RESPONSE_OK || !(m[4] & MBOX_RESPONSE_OK))
	{
		fprintf(stderr, "The firmware did not answer the property $%08lx (reply $%08lx, $%08lx).\n",
			tag, code, m[4]);

		return (FALSE);
	}

	return (TRUE);
}

/**********************************************************
 **
 ** mbox_call()
 **
 ** Sends the message m through mailbox.resource. Once the
 ** firmware failed to answer, it is not tried again in this
 ** run.
 **
 **********************************************************/

STATIC BOOL mbox_call(ULONG * m)
{
	if (!MailboxBase || mbox_dead)
	{
		return (FALSE);
	}

	MB_RawCommand(m);

	if (m[0] == MBOX_FAILED)
	{
		mbox_dead = TRUE;

		fprintf(stderr, "The VideoCore mailbox did not answer.\n");

		return (FALSE);
	}

	return (mbox_answered(m));
}

/**********************************************************
 ** 
 ** mbox_get_board_macaddr()
 ** 
 **********************************************************/

BOOL mbox_get_board_macaddr(
	ULONG *a, // mac address low
	ULONG *b) // mac address high
{
	ULONG *m = MBOX_REQUEST();             // m[] addr
	ULONG  n = MBOX_SIZE(5);               // m[] size
	
	m[0] = n;                              // Message size in bytes
	m[1] = 0;                              // Process request
	m[2] = TAG_GET_BOARD_MACADDR;          // Tag identifier
	m[3] = 8;                              // Response size in bytes
	m[4] = 0;                              // Request
	m[5] = 0;                              // Response[0]: MAC addr 4 bytes
	m[6] = 0;                              // Response[1]: MAC addr 2 bytes
	m[7] = 0;                              // End of message
	
	if (!MBOX_SEND())                      // Send request
	{
		return (FALSE);
	}
	
	if (a) *a = LE32(m[5]);                // mac address bytes 0-3, in memory order
	if (b) *b = LE32(m[6]);                // mac address bytes 4-5
	
	return (TRUE);
}

/**********************************************************
 ** 
 ** mbox_get_board_model()
 ** 
 **********************************************************/

BOOL mbox_get_board_revision(
	ULONG *a) // board revision code
{
	ULONG  revision;

	// The DeviceTree has the revision code, as Linux reads it

	revision = GetPropInt("/system", "linux,revision");

	/* The mailbox only without it. Without a mailbox there is no buffer either: a request
	   would be written at address 0 */

	if (revision == 0 && mbox_init())
	{
		ULONG *m = MBOX_REQUEST();             // m[] addr
		ULONG  n = MBOX_SIZE(4);               // m[] size

		// Only the revision: the board model tag is obsolete, the Pi 5 firmware
		// does not support it and drops the tags that travel with it

		m[0] = n;                        // Message size in bytes
		m[1] = 0;                              // Process request
		m[2] = TAG_GET_BOARD_REVISION;   // Tag identifier
		m[3] = 4;                        // Response size in bytes
		m[4] = 0;                              // Request
		m[5] = 0;                              // Response[0]: revision
		m[6] = 0;                              // End of message

		if (MBOX_SEND())                       // Send request
		{
			revision = m[5];
		}
	}

	if (a) *a = revision;                  // board revision

	return (revision != 0);
}

/**********************************************************
 ** 
 ** mbox_get_boardserial()
 ** 
 **********************************************************/

BOOL mbox_get_board_serial(
	ULONG *a, // serial-number high
	ULONG *b) // serial-number low
{
	ULONG *m = MBOX_REQUEST();             // m[] addr
	ULONG  n = MBOX_SIZE(5);               // m[] size
	
	m[0] = n;                              // Message size in bytes
	m[1] = 0;                              // Process request
	m[2] = TAG_GET_BOARD_SERIAL;           // Tag identifier
	m[3] = 8;                              // Response size in bytes
	m[4] = 0;                              // Request
	m[5] = 0;                              // Response[0]: low
	m[6] = 0;                              // Response[1]: high
	m[7] = 0;                              // End of message
	
	if (!MBOX_SEND())                      // Send request
	{
		return (FALSE);
	}
	
	if (a) *a = m[6];                      // serial-number high
	if (b) *b = m[5];                      // serial-number low
	
	return (TRUE);
}

/**********************************************************
 ** 
 ** mbox_get_clock_rate()
 ** 
 **********************************************************/

BOOL mbox_get_clock_rate(
	ULONG id, // clock id
	ULONG *a, // clock rate
	ULONG *b, // clock rate measured
	ULONG *c, // clock rate min
	ULONG *d) // clock rate max
{
	ULONG *m = MBOX_REQUEST();             // m[] addr
	ULONG  n = MBOX_SIZE(4*5);             // m[] size
	
	m[ 0] = n;                             // Message size in bytes
	m[ 1] = 0;                             // Process request
	m[ 2] = TAG_GET_CLOCK_RATE;            // Tag identifier
	m[ 3] = 8;                             // Response size in bytes
	m[ 4] = 0;                             // Request
	m[ 5] = id;                            // Response[0]
	m[ 6] = 0;                             // Response[1]
	m[ 7] = TAG_GET_CLOCK_RATE_M;          // Tag identifier
	m[ 8] = 8;                             // Response size in bytes
	m[ 9] = 0;                             // Request
	m[10] = id;                            // Response[0]
	m[11] = 0;                             // Response[1]
	m[12] = TAG_GET_CLOCKRATE_MIN;         // Tag identifier
	m[13] = 8;                             // Response size in bytes
	m[14] = 0;                             // Request
	m[15] = id;                            // Response[0]
	m[16] = 0;                             // Response[1]
	m[17] = TAG_GET_CLOCKRATE_MAX;         // Tag identifier
	m[18] = 8;                             // Response size in bytes
	m[19] = 0;                             // Request
	m[20] = id;                            // Response[0]
	m[21] = 0;                             // Response[1]
	m[22] = 0;                             // End of message
	
	if (!MBOX_SEND())                      // Send request
	{
		return (FALSE);
	}
	
	if (a) *a = m[ 6];                     // clock rate
	if (b) *b = m[11];                     // clock rate measured
	if (c) *c = m[16];                     // clock rate min
	if (d) *d = m[21];                     // clock rate max
	
	return (TRUE);
}

/**********************************************************
 ** 
 ** mbox_get_clock_state()
 ** 
 **********************************************************/

BOOL mbox_get_clock_state(
	ULONG id, // clock id
	ULONG *a) // clock state
{
	ULONG *m = MBOX_REQUEST();             // m[] addr
	ULONG  n = MBOX_SIZE(5);               // m[] size
	
	m[0] = n;                              // Message size in bytes
	m[1] = 0;                              // Process request
	m[2] = TAG_GET_CLOCK_STATE;            // Tag identifier
	m[3] = 8;                              // Response size in bytes
	m[4] = 0;                              // Request
	m[5] = id;                             // Response[0]
	m[6] = 0;                              // Response[1]
	m[7] = 0;                              // End of message
	
	if (!MBOX_SEND())                      // Send request
	{
		return (FALSE);
	}
	
	if (a) *a = m[6];                      // clock state
	
	return (TRUE);
}

/**********************************************************
 ** 
 ** mbox_get_command_line()
 ** 
 **********************************************************/

BOOL mbox_get_command_line(
	STRPTR *a) // string
{
	ULONG *m = MBOX_REQUEST();             // m[] addr
	ULONG  n = MBOX_SIZE(3+1024/4);        // m[] size: the 1024 bytes of the string are 256 words
	ULONG  i;

	memset(m, 0, n);                       // The string, and the end tag after it (m[261])

	m[0] = n;                              // Message size in bytes
	m[1] = 0;                              // Process request
	m[2] = TAG_GET_COMMAND_LINE;           // Tag identifier
	m[3] = 1024;                           // Response size in bytes
	m[4] = 0;                              // Request

	if (!MBOX_SEND())                      // Send request
	{
		return (FALSE);
	}

	/* The resource swapped every word: put the bytes of the string back in order */

	for (i = 0; i < 1024/4; i++)
	{
		m[5 + i] = LE32(m[5 + i]);
	}

	((UBYTE *)&m[5])[1023] = 0;            // NULL-termination, inside the string buffer

	if (a) *a = (STRPTR)&m[5];             // string address
	
	return (TRUE);
}

/**********************************************************
 ** 
 ** mbox_get_firmware_revision()
 ** 
 **********************************************************/

BOOL mbox_get_firmware_revision(
	ULONG *a) // firmware revision
{
	ULONG *m = MBOX_REQUEST();             // m[] addr
	ULONG  n = MBOX_SIZE(4);               // m[] size
	
	m[0] = n;                              // Message size in bytes
	m[1] = 0;                              // Process request
	m[2] = TAG_GET_FIRMWARE_REV;           // Tag identifier
	m[3] = 4;                              // Response size in bytes
	m[4] = 0;                              // Request
	m[5] = 0;                              // Response[0]
	m[6] = 0;                              // End of message
	
	if (!MBOX_SEND())                      // Send request
	{
		return (FALSE);
	}
	
	if (a) *a = m[5];                      // firmware revision
	
	return (TRUE);
}

/**********************************************************
 ** 
 ** mbox_get_memory()
 ** 
 **********************************************************/

BOOL mbox_get_memory(
	ULONG *a, // ARM memory base address
	ULONG *b, // ARM memory size in bytes
	ULONG *c, // VC4 memory base address
	ULONG *d) // VC4 memory size in bytes
{
	ULONG *m = MBOX_REQUEST();             // m[] addr
	ULONG  n = MBOX_SIZE(5+5);             // m[] size
	
	m[ 0] = n;                             // Message size in bytes
	m[ 1] = 0;                             // Process request
	m[ 2] = TAG_GET_ARM_MEMORY;            // Tag identifier
	m[ 3] = 8;                             // Response size in bytes
	m[ 4] = 0;                             // Request
	m[ 5] = 0;                             // Response[0]: base
	m[ 6] = 0;                             // Response[1]: size
	m[ 7] = TAG_GET_VC_MEMORY;             // Tag identifier
	m[ 8] = 8;                             // Response size in bytes
	m[ 9] = 0;                             // Request
	m[10] = 0;                             // Response[0]: base
	m[11] = 0;                             // Response[1]: size
	m[12] = 0;                             // End of message
	
	if (!MBOX_SEND())                      // Send request
	{
		return (FALSE);
	}
	
	if (a) *a = m[ 5];                     // ARM memory base address
	if (b) *b = m[ 6];                     // ARM memory size in bytes
	if (c) *c = m[10];                     // VC4 memory base address
	if (d) *d = m[11];                     // VC4 memory size in bytes
	
	return (TRUE);
}

/**********************************************************
 ** 
 ** mbox_get_power_state()
 ** 
 **********************************************************/

BOOL mbox_get_power_state(
	ULONG id, // device id
	ULONG *a, // power state
	ULONG *b) // power timing
{
	ULONG *m = MBOX_REQUEST();             // m[] addr
	ULONG  n = MBOX_SIZE(5+5);             // m[] size
	
	m[ 0] = n;                             // Message size in bytes
	m[ 1] = 0;                             // Process request
	m[ 2] = TAG_GET_POWER_STATE;           // Tag identifier
	m[ 3] = 8;                             // Response size in bytes
	m[ 4] = 0;                             // Request
	m[ 5] = id;                            // Response[0]: id
	m[ 6] = 0;                             // Response[1]: state
	m[ 7] = TAG_GET_POWER_TIMING;          // Tag identifier
	m[ 8] = 8;                             // Response size in bytes
	m[ 9] = 0;                             // Request
	m[10] = id;                            // Response[0]: id
	m[11] = 0;                             // Response[1]: timing
	m[12] = 0;                             // End of message
	
	if (!MBOX_SEND())                      // Send request
	{
		return (FALSE);
	}
	
	if (a) *a = m[ 6];                     // power status
	if (b) *b = m[11];                     // power timing
	
	return (TRUE);
}

/**********************************************************
 ** 
 ** mbox_get_temperature()
 ** 
 **********************************************************/

BOOL mbox_get_temperature(
	ULONG id, // temperature id
	ULONG *a, // temperature
	ULONG *b) // temperature max
{
	ULONG *m = MBOX_REQUEST();             // m[] addr
	ULONG  n = MBOX_SIZE(5+5);             // m[] size
	
	m[ 0] = n;                             // Message size in bytes
	m[ 1] = 0;                             // Process request
	m[ 2] = TAG_GET_TEMPERATURE;           // Tag identifier
	m[ 3] = 8;                             // Response size in bytes
	m[ 4] = 0;                             // Request
	m[ 5] = id;                            // Response[0]: id
	m[ 6] = 0;                             // Response[1]: temp
	m[ 7] = TAG_GET_TEMPERATURE_MAX;       // Tag identifier
	m[ 8] = 8;                             // Response size in bytes
	m[ 9] = 0;                             // Request
	m[10] = id;                            // Response[0]: id
	m[11] = 0;                             // Response[1]: temp
	m[12] = 0;                             // End of message
	
	if (!MBOX_SEND())                      // Send request
	{
		return (FALSE);
	}
	
	if (a) *a = m[1+(1*5)];                // temperature
	if (b) *b = m[1+(2*5)];                // temperature max
	
	return (TRUE);
}

/**********************************************************
 ** 
 ** mbox_get_voltage()
 ** 
 **********************************************************/

BOOL mbox_get_voltage(
	ULONG id, // voltage id
	ULONG *a, // voltage
	ULONG *b, // voltage min
	ULONG *c) // voltage max
{
	ULONG *m = MBOX_REQUEST();             // m[] addr
	ULONG  n = MBOX_SIZE(5+5+5);           // m[] size
	
	m[ 0] = n;                             // Message size in bytes
	m[ 1] = 0;                             // Process request
	m[ 2] = TAG_GET_VOLTAGE;               // Tag identifier
	m[ 3] = 8;                             // Response size in bytes
	m[ 4] = 0;                             // Request
	m[ 5] = id;                            // Response[0]: id
	m[ 6] = 0;                             // Response[1]: voltage
	m[ 7] = TAG_GET_VOLTAGE_MIN;           // Tag identifier
	m[ 8] = 8;                             // Response size in bytes
	m[ 9] = 0;                             // Request
	m[10] = id;                            // Response[0]: id
	m[11] = 0;                             // Response[1]: voltage
	m[12] = TAG_GET_VOLTAGE_MAX;           // Tag identifier
	m[13] = 8;                             // Response size in bytes
	m[14] = 0;                             // Request
	m[15] = id;                            // Response[0]: id
	m[16] = 0;                             // Response[1]: voltage
	m[17] = 0;                             // End of message
	
	if (!MBOX_SEND())                      // Send request
	{
		return (FALSE);
	}
	
	if (a) *a = m[1+(1*5)];                // voltage
	if (b) *b = m[1+(2*5)];                // voltage min
	if (c) *c = m[1+(3*5)];                // voltage max
	
	return (TRUE);
}

/**********************************************************
 ** 
 ** END OF FILE
 ** 
 **********************************************************/
