# SPDX-License-Identifier: GPL-3.0-or-later
# Dolphin's own CMake, with its libretro core only, as a UWP library: built with Ninja in Visual
# Studio's UWP environment (vcvarsall x64 uwp), what a Visual Studio UWP project would set given by
# hand. WindowsApp.lib takes kernel32's place, so the library imports only what a UWP app may.
set(LIBRETRO ON CACHE BOOL "" FORCE)
set(ENABLE_VULKAN OFF CACHE BOOL "" FORCE)
set(USE_MGBA OFF CACHE BOOL "" FORCE)
set(ENABLE_LTO OFF CACHE BOOL "" FORCE)
set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY CACHE STRING "" FORCE)
set(uwp "/DWINAPI_FAMILY=WINAPI_FAMILY_APP /D_UNICODE /DUNICODE")
set(CMAKE_C_FLAGS "/DWIN32 /D_WINDOWS ${uwp}" CACHE STRING "" FORCE)
set(CMAKE_CXX_FLAGS "/DWIN32 /D_WINDOWS /EHsc /GR ${uwp}" CACHE STRING "" FORCE)
set(CMAKE_SHARED_LINKER_FLAGS "/APPCONTAINER /NODEFAULTLIB:kernel32.lib" CACHE STRING "" FORCE)
set(CMAKE_C_STANDARD_LIBRARIES "WindowsApp.lib" CACHE STRING "" FORCE)
set(CMAKE_CXX_STANDARD_LIBRARIES "WindowsApp.lib" CACHE STRING "" FORCE)
