# SPDX-License-Identifier: GPL-3.0-or-later
# One libretro core as a UWP DLL for Arara's package (src/jadyx/app/native_classic.cpp), from a pinned
# checkout and the list of its own sources in cores/<core>.cmake. Configured once a core:
#   cmake -S tools/xbox/classic -B <dir> -DCMAKE_SYSTEM_NAME=WindowsStore -DCMAKE_SYSTEM_VERSION=10.0
#         -DCLASSIC_CORE=mesen -DCLASSIC_CORE_SOURCE=<checkout>
cmake_minimum_required(VERSION 3.20)
project(arara_classic_core C CXX)

set(CLASSIC_CORE "" CACHE STRING "The core's recipe in cores/")
set(CLASSIC_CORE_SOURCE "" CACHE PATH "The pinned checkout of the core")
if(NOT CLASSIC_CORE OR NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cores/${CLASSIC_CORE}.cmake")
    message(FATAL_ERROR "classic core: no recipe for '${CLASSIC_CORE}'")
endif()
if(NOT EXISTS "${CLASSIC_CORE_SOURCE}")
    message(FATAL_ERROR "classic core: no checkout at '${CLASSIC_CORE_SOURCE}'")
endif()
include("${CMAKE_CURRENT_SOURCE_DIR}/cores/${CLASSIC_CORE}.cmake")

list(TRANSFORM CORE_SOURCES PREPEND "${CLASSIC_CORE_SOURCE}/")
list(TRANSFORM CORE_INCLUDES PREPEND "${CLASSIC_CORE_SOURCE}/")
# CORE_EXTRA_SOURCES and CORE_EXTRA_INCLUDES are files of this folder (generated headers a core's own
# build would make), CORE_COMPILE_OPTIONS what its own MSVC build passes, CORE_PATCH a patch in
# patches/ that build-classic-cores.ps1 applies to the checkout first.
add_library(${CORE_OUTPUT} SHARED ${CORE_SOURCES} ${CORE_EXTRA_SOURCES})
set_target_properties(${CORE_OUTPUT} PROPERTIES PREFIX "" OUTPUT_NAME ${CORE_OUTPUT})
# C11 at least: MSVC's C only knows _Static_assert from /std:c11 on.
if(NOT DEFINED CORE_C_STANDARD)
    set(CORE_C_STANDARD 11)
endif()
set_target_properties(${CORE_OUTPUT} PROPERTIES C_STANDARD ${CORE_C_STANDARD})
if(DEFINED CORE_CXX_STANDARD)
    set_target_properties(${CORE_OUTPUT} PROPERTIES CXX_STANDARD ${CORE_CXX_STANDARD} CXX_STANDARD_REQUIRED ON)
endif()
target_include_directories(${CORE_OUTPUT} PRIVATE ${CORE_EXTRA_INCLUDES} ${CORE_INCLUDES})
target_compile_definitions(${CORE_OUTPUT} PRIVATE ${CORE_DEFINES} _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS NOMINMAX)
target_link_libraries(${CORE_OUTPUT} PRIVATE ${CORE_LINK_LIBRARIES})
if(NOT MSVC)
    target_link_libraries(${CORE_OUTPUT} PRIVATE m) # Only for trying a recipe on a computer.
endif()
if(MSVC)
    # The core's own code, as its authors build it: no warnings of ours turned into errors.
    target_compile_options(${CORE_OUTPUT} PRIVATE /O2 /W0 /MP /EHsc /utf-8 /bigobj /sdl- ${CORE_COMPILE_OPTIONS})
    # On the C++ files only: the Visual Studio generator gives a language expression to both languages.
    # On the C files only, likewise.
    if(CORE_C_FORCE_INCLUDES)
        set(c_sources ${CORE_SOURCES})
        list(FILTER c_sources INCLUDE REGEX "\\.c$")
        foreach(header IN LISTS CORE_C_FORCE_INCLUDES)
            set_property(SOURCE ${c_sources} APPEND PROPERTY COMPILE_OPTIONS /FI${header})
        endforeach()
    endif()
    if(CORE_CXX_FORCE_INCLUDES)
        set(cxx_sources ${CORE_SOURCES})
        list(FILTER cxx_sources INCLUDE REGEX "\\.(cpp|cc|cxx)$")
        foreach(header IN LISTS CORE_CXX_FORCE_INCLUDES)
            set_property(SOURCE ${cxx_sources} APPEND PROPERTY COMPILE_OPTIONS /FI${header})
        endforeach()
    endif()
    # A UWP app's library: no Windows Runtime metadata, only what the app container allows.
    target_link_options(${CORE_OUTPUT} PRIVATE /APPCONTAINER /OPT:REF /OPT:ICF)
endif()
# Built outside a Visual Studio UWP project (clang-cl with Ninja, in vcvarsall's UWP environment):
# what such a project would set, by hand. WindowsApp.lib takes kernel32's place, so the library
# imports only what a UWP app may.
if(CLASSIC_UWP_BY_HAND)
    # The STL checks clang-cl's version; Visual Studio's own clang-cl is used when it is there.
    target_compile_definitions(${CORE_OUTPUT} PRIVATE WINAPI_FAMILY=WINAPI_FAMILY_APP _UNICODE UNICODE
                               _ALLOW_COMPILER_AND_STL_VERSION_MISMATCH)
    target_link_options(${CORE_OUTPUT} PRIVATE /NODEFAULTLIB:kernel32.lib WindowsApp.lib)
endif()
