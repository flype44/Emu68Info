# Emu68Info build, from WSL (Debian).   make         build/Emu68Info (stripped) and build/Emu68Info.sym (-g twin)
#                                       make clean
#
# m68k-amigaos-gcc 6.5 (Bebbo): make AMIGA_CC=<path> for another build.

AMIGA_CC  ?= $(HOME)/amiga-gcc/bin/m68k-amigaos-gcc
AMIGA_AS  ?= $(HOME)/amiga-gcc/bin/vasmm68k_mot
AMIGA_STRIP ?= $(HOME)/amiga-gcc/bin/m68k-amigaos-strip
SDK_INC   ?= /mnt/c/Developers/SDK/Include_H

# -fno-peephole2: gcc 6.5.0b 250215183648's m68k peephole2 merges two clears of adjacent fields of different sizes
# into one clr.l (found 2026-11-21, amigaos_gcc skill's repro.c); -fno-if-conversion: it tests a 64-bit value by its
# high half only (2026-11-23, repro-ifconv.c). Both stay until a newer build is checked.
# -Wno-parentheses: the codebase's idiom is "if (key = DT_OpenKey(...))", which SAS/C accepted without a word.
CFLAGS  = -noixemul -O2 -fno-peephole2 -fno-if-conversion -m68020 -std=gnu89 -g -Wall -Wextra -Wno-pointer-sign -Wno-parentheses \
          -Iinclude -idirafter $(SDK_INC)
ASFLAGS = -Fhunk -m68020 -m68882 -quiet

SRC     = src
BUILD   = build
OBJECTS = $(BUILD)/Main.o $(BUILD)/Core.o $(BUILD)/Amiga.o $(BUILD)/Board.o $(BUILD)/DeviceTree.o $(BUILD)/Assembly.o $(BUILD)/MailBox.o $(BUILD)/Emu68Info.o $(BUILD)/PowerPC.o

all: $(BUILD)/Emu68Info

$(BUILD)/Emu68Info: $(BUILD)/Emu68Info.sym
	$(AMIGA_STRIP) -o $@ $<

$(BUILD)/Emu68Info.sym: $(OBJECTS)
	$(AMIGA_CC) $(CFLAGS) -o $@ $(OBJECTS)

# -MMD -MP: gcc writes the headers each object reads (build/*.d), a change in one of them, in include/ too, rebuilds it
$(BUILD)/%.o: $(SRC)/%.c Makefile | $(BUILD)
	$(AMIGA_CC) $(CFLAGS) -MMD -MP -c -o $@ $<

$(BUILD)/Assembly.o: $(SRC)/Assembly.a Makefile | $(BUILD)
	$(AMIGA_AS) $(ASFLAGS) -o $@ $<

$(BUILD):
	mkdir -p $(BUILD)

-include $(OBJECTS:.o=.d)

clean:
	rm -f $(OBJECTS) $(OBJECTS:.o=.d) $(BUILD)/Emu68Info $(BUILD)/Emu68Info.sym

.PHONY: all clean
