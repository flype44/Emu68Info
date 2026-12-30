cmake_minimum_required(VERSION 3.14.0)
project(Emu68Info VERSION 1.9.0 LANGUAGES C)

# The version shown to the user is APP_VERSTRING in src/Main.h; the one above only names the project.
#
# Standalone (bebbo's m68k-amigaos-gcc 6.5, from WSL or Linux):
#
#   cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain.cmake [-DTOOLCHAIN_PATH=~/amiga-gcc]
#   cmake --build build
#
# As a subdirectory of Emu68-tools / Emu68Contribs: add_subdirectory(Emu68Info) with the toolchain of the parent.
# The tool needs no devicetree.resource library and no mailbox.resource: the headers are in include/.

# SDI_compiler.h is the only header that is not in the NDK of the toolchain
find_path(SDI_INCLUDE_DIR SDI_compiler.h
    HINTS ${CMAKE_SYSROOT}/include ${CMAKE_SYSROOT}/m68k-amigaos/include ${CMAKE_SYSROOT}/m68k-amigaos/ndk-include
    DOC "Folder holding SDI_compiler.h (Include_H of the SDK)")

find_program(VASM vasmm68k_mot HINTS ${CMAKE_SYSROOT}/bin REQUIRED)
find_program(M68K_STRIP m68k-amigaos-strip HINTS ${CMAKE_SYSROOT}/bin REQUIRED)

# vasm writes a hunk object: elf is not read by this ld, aout refuses "SECTION .text". -m68882: the FPU speed measure
set(ASSEMBLY_O ${CMAKE_CURRENT_BINARY_DIR}/Assembly.o)
add_custom_command(OUTPUT ${ASSEMBLY_O}
    COMMAND ${VASM} -Fhunk -m68020 -m68882 -quiet -o ${ASSEMBLY_O} ${CMAKE_CURRENT_SOURCE_DIR}/src/Assembly.a
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/Assembly.a
    VERBATIM
)

add_executable(Emu68Info
    src/Main.c
    src/Core.c
    src/Amiga.c
    src/Board.c
    src/DeviceTree.c
    src/MailBox.c
    src/Emu68Info.c
    src/PowerPC.c
    ${ASSEMBLY_O}
)

# -fno-peephole2: gcc 6.5.0b 250215183648's m68k peephole2 merges two clears of adjacent fields of different sizes
# into one clr.l. -fno-if-conversion: it tests a 64-bit value by its high half only. Both stay until a newer build
# is checked (see the Makefile).
# -Wno-parentheses: the codebase's idiom is "if (key = DT_OpenKey(...))".
target_compile_options(Emu68Info PRIVATE
    -noixemul -O2 -fno-peephole2 -fno-if-conversion -m68020 -std=gnu89 -g
    -Wall -Wextra -Wno-pointer-sign -Wno-parentheses)
target_include_directories(Emu68Info PRIVATE include)
if(SDI_INCLUDE_DIR)
    target_compile_options(Emu68Info PRIVATE -idirafter ${SDI_INCLUDE_DIR})
endif()
target_link_options(Emu68Info PRIVATE -noixemul -m68020)
set_source_files_properties(${ASSEMBLY_O} PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)

# Emu68Info.sym keeps the debug symbols, Emu68Info is the stripped one that goes to the Amiga
add_custom_command(TARGET Emu68Info POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:Emu68Info> $<TARGET_FILE:Emu68Info>.sym
    COMMAND ${M68K_STRIP} $<TARGET_FILE:Emu68Info>
    VERBATIM
)

install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/Emu68Info DESTINATION Emu68Info/)
