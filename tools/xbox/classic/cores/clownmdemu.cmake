# clownmdemu, AGPL-3.0: the sources its libretro Makefile builds, at the pinned revision.
set(CORE_OUTPUT clownmdemu_libretro)
set(CORE_DEFINES NDEBUG "GIT_VERSION=\"arara\"")
set(CORE_INCLUDES libretro-common/include)
set(CORE_SOURCES
    unity.c
)
