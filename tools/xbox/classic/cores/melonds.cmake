# melonDS (Nintendo DS), GPL-3.0: the libretro Makefile.common list at the pinned revision, with its
# software renderer (no OpenGL), its threaded 3D and without the JIT. FreeBIOS stands in for the DS's
# own BIOS and firmware when they are not in the system folder.
# toolset: ClangCL
# It is written for GCC and Clang (__builtin_ctz, arrays sized at run time), which clang-cl takes; a few
# POSIX calls come from ../posix. patches/melonds.patch makes its libretro-common a plain Win32 one.
set(CORE_OUTPUT melonds_libretro)
set(CORE_DEFINES __LIBRETRO__ HAVE_THREADS HAVE_WIFI "MELONDS_VERSION=\"0.9.3\"" "GIT_VERSION=\"arara\"")
set(CORE_CXX_STANDARD 17)
set(CORE_INCLUDES src/libretro/libretro-common/include src/libretro src src/teakra/include src/teakra/src)
set(CORE_SOURCES
    src/xxhash/xxhash.c
    src/tiny-AES-c/aes.c
    src/fatfs/diskio.c
    src/fatfs/ff.c
    src/fatfs/ffsystem.c
    src/fatfs/ffunicode.c
    src/sha1/sha1.c
    src/libretro/libretro-common/streams/memory_stream.c
    src/libretro/libretro-common/compat/compat_strl.c
    src/libretro/libretro-common/compat/fopen_utf8.c
    src/libretro/libretro-common/compat/compat_posix_string.c
    src/libretro/libretro-common/compat/compat_strcasestr.c
    src/libretro/libretro-common/encodings/encoding_utf.c
    src/libretro/libretro-common/file/file_path.c
    src/libretro/libretro-common/streams/file_stream.c
    src/libretro/libretro-common/streams/file_stream_transforms.c
    src/libretro/libretro-common/string/stdstring.c
    src/libretro/libretro-common/vfs/vfs_implementation.c
    src/NDS.cpp
    src/AREngine.cpp
    src/ARCodeFile.cpp
    src/ARM.cpp
    src/ARMInterpreter.cpp
    src/ARMInterpreter_ALU.cpp
    src/ARMInterpreter_Branch.cpp
    src/ARMInterpreter_LoadStore.cpp
    src/CP15.cpp
    src/CRC32.cpp
    src/DMA.cpp
    src/DSi.cpp
    src/DSi_AES.cpp
    src/DSi_Camera.cpp
    src/DSi_DSP.cpp
    src/DSi_I2C.cpp
    src/DSi_NAND.cpp
    src/DSi_NDMA.cpp
    src/DSi_NWifi.cpp
    src/DSi_SD.cpp
    src/DSi_SPI_TSC.cpp
    src/DSiCrypto.cpp
    src/GBACart.cpp
    src/GPU.cpp
    src/GPU2D.cpp
    src/GPU2D_Soft.cpp
    src/GPU3D.cpp
    src/GPU3D_Soft.cpp
    src/NDSCart.cpp
    src/NDSCart_SRAMManager.cpp
    src/RTC.cpp
    src/Savestate.cpp
    src/SPI.cpp
    src/SPU.cpp
    src/Wifi.cpp
    src/WifiAP.cpp
    src/frontend/Util_ROM.cpp
    src/libretro/config.cpp
    src/libretro/input.cpp
    src/libretro/libretro.cpp
    src/libretro/platform.cpp
    src/libretro/screenlayout.cpp
    src/libretro/utils.cpp
    src/teakra/src/ahbm.cpp
    src/teakra/src/apbp.cpp
    src/teakra/src/btdmp.cpp
    src/teakra/src/disassembler_c.cpp
    src/teakra/src/disassembler.cpp
    src/teakra/src/dma.cpp
    src/teakra/src/memory_interface.cpp
    src/teakra/src/mmio.cpp
    src/teakra/src/parser.cpp
    src/teakra/src/processor.cpp
    src/teakra/src/teakra_c.cpp
    src/teakra/src/teakra.cpp
    src/teakra/src/timer.cpp
    src/libretro/libretro-common/rthreads/rthreads.c
    src/libretro/libretro-common/rthreads/rsemaphore.c
)
set(CORE_COMPILE_OPTIONS -Wno-everything)
set(CORE_EXTRA_INCLUDES ${CMAKE_CURRENT_LIST_DIR}/../posix)
set(CORE_C_FORCE_INCLUDES ${CMAKE_CURRENT_LIST_DIR}/../posix/posix-compat.h)
set(CORE_CXX_FORCE_INCLUDES ${CMAKE_CURRENT_LIST_DIR}/../posix/posix-compat.h)
