# SPDX-License-Identifier: GPL-3.0-or-later
# Dolphin's own CMake, with its libretro core only, as a library a UWP app can load: built with Ninja
# in Visual Studio's UWP environment (vcvarsall x64 uwp, the app CRT). It compiles as for the desktop,
# but links only against WindowsApp.lib and the few libraries every app has, so whatever it needs
# that an app may not call shows up as a missing symbol.
set(LIBRETRO ON CACHE BOOL "" FORCE)
set(ARARA_UWP ON CACHE BOOL "" FORCE)
set(ENABLE_VULKAN OFF CACHE BOOL "" FORCE)
set(USE_MGBA OFF CACHE BOOL "" FORCE)
set(ENABLE_LTO OFF CACHE BOOL "" FORCE)
set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY CACHE STRING "" FORCE)
# Checks that only compile here (a library, not a program, is linked: see above) take every function
# as there; the ones that are not, on Windows, are said so.
set(HAVE_POSIX_MEMALIGN "" CACHE INTERNAL "")
set(nodefault "")
foreach(lib kernel32 user32 gdi32 winspool shell32 ole32 oleaut32 comdlg32 advapi32 winmm setupapi hid
            iphlpapi qwave shlwapi dwmapi cfgmgr32 pathcch avrt version)
    string(APPEND nodefault " /NODEFAULTLIB:${lib}.lib")
endforeach()
set(CMAKE_SHARED_LINKER_FLAGS "/APPCONTAINER${nodefault}" CACHE STRING "" FORCE)
set(CMAKE_C_STANDARD_LIBRARIES "WindowsApp.lib" CACHE STRING "" FORCE)
set(CMAKE_CXX_STANDARD_LIBRARIES "WindowsApp.lib" CACHE STRING "" FORCE)
