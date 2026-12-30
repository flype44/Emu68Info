# Compute Module 5 (Raspberry Pi 5 family) support

On a CM5 the tool used to freeze the 68k at 100% CPU as soon as it asked the firmware for anything (board, clocks,
power). Three things differ from the Pi 3 / Pi 4, and each needed its own fix.

## 1. Where the mailbox is

On the Pi 3 / Pi 4 the soc node is `/soc` and Emu68 patches its `ranges` (0x7E000000 -> 0xF2000000): the m68k
address of the mailbox is `/aliases/mailbox` translated through the `ranges` of its parent (mailbox at `$F200B880`).

On the Pi 5 family the soc node is `/soc@107c000000`, its `ranges` keep 64-bit CPU addresses and are **not** patched:
translating them gives an address the 68k cannot reach, and the wait loop on the status register never ends. Emu68
exports the right m68k address in the `mbox-reg` property of a node below `/emu68` (`$F2013880` on the CM5).

`mbox_find()` (`src/MailBox.c`) reads that property first, and only then falls back to the `ranges` translation (cells
taken from the soc node, lengths checked, the high CPU words must be 0).

## 2. Never wait forever

- A transaction that does not finish in 3 seconds marks the mailbox dead for the run: `mbox_failed()` turns into
  `RETURN_ERROR` and a message goes to stderr.
- The reply is matched to the request by its address and channel. The request buffer is in Fast RAM and is kept after
  a timeout (the firmware may still write into it).
- Every getter returns a BOOL: no value is printed after a failure. The reply codes are read in `mbox_answered()`, as
  the firmware refuses some tags.
- Nothing is locked against other users of the mailbox (VideoCore.card, eMMC, WiFi...).

## 3. What the Pi 5 firmware answers differently

- It drops the tags that follow the obsolete board-model tag: the board model and the board revision are asked one tag
  per message. The model tag itself is unsupported, so the board name comes from the DeviceTree.
- The new-style revision code is decoded for the BCM2712:

  | Bits | Meaning |
  |---|---|
  | 31 | over-voltage NOT allowed (0 = allowed) |
  | 20-22 | memory: 0 = 256 MB ... 3 = 2 GB ... 6 = 16 GB, 7 = other (`/chosen/rpi-sdram-size-gbit`) |
  | 12-15 | processor: 3 = BCM2711, 4 = BCM2712 |
  | 4-11 | type: 0x14 CM4, 0x15 CM4S, 0x17 Pi 5, 0x18 CM5, 0x19 500, 0x1A CM5 Lite, 0x1B CM0 |

  The revision is read from `/system/linux,revision`; the mailbox is only asked when it is missing.
- `vc_mem.mem_size` is the VideoCore window, not the RAM: the memory given to the Amiga is the Fast RAM
  Exec got (`/memory@0/reg` can describe more than that on 4 GB boards).
- The firmware does not answer the DMA channels property: they are read from the DeviceTree
  (`brcm,dma-channel-mask`).
- The firmware's maximum core voltage ignores `over_voltage`: it is not shown as "max safe".

## Status

Tested by a user on a CM5 Lite 2 GB: `BOARD` works, no freeze. `mbox_find()` was also run on the device trees of a
Pi 4, a CM4 and a Pi 3 A+ (host only). Not yet run on a real Pi 4 since the migration from SAS/C.
