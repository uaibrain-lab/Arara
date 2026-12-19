# bsnes, GPL-3.0: the sources its libretro Makefile builds, at the pinned revision.
# toolset: ClangCL
# Its Super Game Boy (SameBoy) is written in GNU C (statement expressions, __typeof__), which MSVC
# does not take; clang-cl does, with the same headers and CRT. libco switches with Windows fibers:
# its own switch would make memory executable, which a UWP app may not.
set(CORE_OUTPUT bsnes_libretro)
set(CORE_CXX_STANDARD 17)
set(CORE_DEFINES LIBCO_FIBER DISABLE_DEBUGGER GB_INTERNAL "GIT_VERSION=\"arara\"" SFC_LAGFIX STDC_HEADERS __LIBRETRO__ __STDC_LIMIT_MACROS)
set(CORE_INCLUDES . bsnes bsnes/gb bsnes/sfc)
set(CORE_SOURCES
    libco/libco.c
    bsnes/gb/Core/apu.c
    bsnes/gb/Core/camera.c
    bsnes/gb/Core/display.c
    bsnes/gb/Core/gb.c
    bsnes/gb/Core/joypad.c
    bsnes/gb/Core/mbc.c
    bsnes/gb/Core/memory.c
    bsnes/gb/Core/printer.c
    bsnes/gb/Core/random.c
    bsnes/gb/Core/rewind.c
    bsnes/gb/Core/save_state.c
    bsnes/gb/Core/sgb.c
    bsnes/gb/Core/sm83_cpu.c
    bsnes/gb/Core/symbol_hash.c
    bsnes/gb/Core/timing.c
    bsnes/target-libretro/libretro.cpp
    bsnes/emulator/emulator.cpp
    bsnes/filter/filter.cpp
    bsnes/lzma/lzma.cpp
    bsnes/sfc/interface/interface.cpp
    bsnes/sfc/system/system.cpp
    bsnes/sfc/controller/controller.cpp
    bsnes/sfc/cartridge/cartridge.cpp
    bsnes/sfc/memory/memory.cpp
    bsnes/sfc/cpu/cpu.cpp
    bsnes/sfc/smp/smp.cpp
    bsnes/sfc/dsp/dsp.cpp
    bsnes/sfc/ppu/ppu.cpp
    bsnes/sfc/ppu-fast/ppu.cpp
    bsnes/sfc/expansion/expansion.cpp
    bsnes/sfc/coprocessor/coprocessor.cpp
    bsnes/sfc/slot/slot.cpp
    bsnes/processor/arm7tdmi/arm7tdmi.cpp
    bsnes/processor/spc700/spc700.cpp
    bsnes/processor/wdc65816/wdc65816.cpp
)
set(CORE_COMPILE_OPTIONS -Wno-everything)
set(CORE_C_FORCE_INCLUDES ${CMAKE_CURRENT_LIST_DIR}/../bsnes/c-compat.h)
set(CORE_EXTRA_INCLUDES ${CMAKE_CURRENT_LIST_DIR}/../bsnes/compat)
