# Compute Module 5 (Raspberry Pi 5 family) support

On a CM5 the tool used to freeze the 68k at 100% CPU as soon as it asked the firmware for anything (board, clocks,
power). Three things differ from the Pi 3 / Pi 4, and each needed its own fix.

## 1. Where the mailbox is

On the Pi 3 / Pi 4 the soc node is `/soc` and Emu68 patches its `ranges` (0x7E000000 -> 0xF2000000): the m68k
address of the mailbox is `/aliases/mailbox` translated through the `ranges` of its parent (mailbox at `$F200B880`).

On the Pi 5 family the soc node is `/soc@107c000000`, its `ranges` keep 64-bit CPU addresses and are **not** patched:
translating them gives an address the 68k cannot reach, and the wait loop on the status register never ends. Emu68
exports the right m68k address in the `mbox-reg` property of a node below `/emu68`.

That address belongs to the Emu68 build, not to the board: never hard-code it. Two trees of the same board (CM5 Lite
Rev 1.0, 2 GB, revision `0x00B041A0`), both Emu68 1.1.0-beta.2:

| Emu68 build | `mbox-reg` | Tree |
|---|---|---|
| 29.11.2026 | `$F2013880` | `DeviceTree_CM5.txt` |
| 10.12.2026 | `$F4013880` | `DeviceTree_CM5_2026-12-10.txt` |

The build of 10.12.2026 also publishes the windows it maps in `/emu68/bcm2712-mmio` (`rp1` at `$F3000000`, `soc-vc7`
at `$F4000000`, `soc-axi` at `$F6000000`).

`mailbox.resource` (in the Emu68 ROM) reads that property; `src/MailBox.c` sends its messages through the resource.

## 2. Never wait forever

- `MB_RawCommand()` gives up after 3 seconds (resource 1.1 and later): `mbox_failed()` then turns into `RETURN_ERROR`
  and a message goes to stderr.
- Every getter returns a BOOL: no value is printed after a failure. The reply codes are read in `mbox_answered()`, as
  the firmware refuses some tags.
- The resource serialises the requests of the programs and drivers that use it.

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
