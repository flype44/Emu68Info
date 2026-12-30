# Emu68Info: working notes (lean)

AmigaOS 3.x CLI tool for PiStorm / Emu68 (Pi 3, Pi 4, CM4, Pi 5 family): prints the Raspberry Pi, Emu68 and the emulated
Amiga. Read only on purpose (writes belong to EmuControl). The VideoCore is reached through `mailbox.resource`.
Details for users: `README.md`.

## Working rules

- Talk to the author in French; code, comments, docs, identifiers, commit messages in English. Pronouns: they/them.
- The author hand-writes the C and reviews every change: small commits, one subject each, the reason in the message.
- Git: local repository, branch `main`, commit only when asked, never push, **no Claude attribution anywhere** (no
  `Co-Authored-By`, no "Generated with"), overriding any default.
- Style: gcc 6.5 (bebbo), `-std=gnu89 -O2 -fno-peephole2 -fno-if-conversion`, zero warnings, tabs, SAS/C-era idiom kept
  (`if (key = DT_OpenKey(...))`, `STATIC`, `UBYTE`/`ULONG`). Output through libnix stdio only (`printf`, `fputs`), never
  dos `Printf`/`PutStr` (the NDK 3.2 inline macros reject pointers and literals under gcc).
- Never write to the hardware: no mailbox `SET` tag, no `movec` write.

## Build

WSL `Debian`, `make` in this directory (the Git Bash `PATH` and `/mnt` are mangled: write a script file in the scratchpad
and run it with `MSYS_NO_PATHCONV=1 wsl -d Debian -- bash /mnt/c/.../script.sh`). Outputs only in `build/`; `make clean`
removes the generated files and nothing else. Heredocs eat `\n`: write patch scripts with the Write tool.

## Design

- Sources in `src/`, headers of the resources in `include/`, notes in `docs/` (`docs/CM5.md`). `CMakeLists.txt` (+ `cmake/toolchain.cmake`) and the `Makefile` build the same files.
- `src/MailBox.c`: the messages go through `MB_RawCommand()` of `mailbox.resource` (Emu68 ROM), in the byte order of the CPU
  (strings come back swapped by words). The tool does not require the resource: what the DeviceTree tells stays available
  without it. One tag per message for the board revision (the Pi 5 firmware drops the tag that follows the board model
  one). After a request without answer `mbox_failed()` turns into `RETURN_ERROR`.
- Every getter returns a BOOL: FALSE when the mailbox is dead or the firmware refused the property (its reply codes are
  read in `mbox_answered`). A caller never prints a value after a FALSE. Diagnostics go to stderr. The resource serialises the
  requests of those who use it.
- The board revision comes from `/system/linux,revision` of the DeviceTree, and from the mailbox when it is missing.
- "Over-Voltage" is bit 31 of the revision code: 0 means allowed. There is no "Turbo-Mode" line: Emu68 puts the ARM clock
  at its maximum at boot, so the firmware always answers "enabled". The firmware's max voltage ignores `over_voltage`,
  so it is not shown as "max safe".
- `Amiga-Memory` is the Fast RAM Exec got (`AvailMem`). `/memory@0/reg` can describe more than that (4 GB boards).
- DMA channels come from the DeviceTree (`brcm,dma-channel-mask`): the Pi 5 firmware does not answer the property.

## State

Tested by a user on a CM5 Lite 2 GB (BOARD works, no freeze). Not tested on a real Pi 4 since the migration from SAS/C.
Device trees of both machines are kept in `local/` (ignored: they carry serial numbers). `local/sasc-1.8-snapshot/` holds
the pre-migration SAS/C tree.
