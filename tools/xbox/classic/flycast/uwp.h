// SPDX-License-Identifier: GPL-3.0-or-later
// parallel-dc (libretro's Flycast) on every C file of a UWP build: Windows 10's declarations, and the
// desktop memory calls it makes as the ones a UWP app may (with the codeGeneration capability).
#pragma once
#if defined(_WIN32)
#include <winapifamily.h>
#if !WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef NTDDI_VERSION
#define NTDDI_VERSION 0x0A000006 /* Windows 10 1803: MapViewOfFile3FromApp */
#endif
/* C's COM macros (IUnknown_Release...), which its renderer uses, defined with the headers' first read. */
#ifndef COBJMACROS
#define COBJMACROS
#endif
#include <windows.h>
#include <fileapifromapp.h>
/* Old 16-bit words the Windows headers keep as macros, which parallel-dc uses as names. */
#undef far
#undef near
#undef small
#undef FAR
#undef NEAR
#define FAR
#define NEAR

#ifdef __cplusplus
extern "C" {
#endif
/* The recompiler's page fault handler: exported to UWP apps, declared only for desktop ones. */
WINBASEAPI PVOID WINAPI AddVectoredExceptionHandler(ULONG First, PVECTORED_EXCEPTION_HANDLER Handler);
WINBASEAPI ULONG WINAPI RemoveVectoredExceptionHandler(PVOID Handle);
#ifdef __cplusplus
}
#endif

/* Executable memory is made writable first, then executable: VirtualAllocFromApp takes no execute
 * protection itself. */
static __inline LPVOID arara_virtual_alloc(LPVOID at, SIZE_T size, DWORD type, DWORD protect)
{
   const DWORD exec = PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
   LPVOID memory;
   DWORD old;
   if (!(protect & exec))
      return VirtualAllocFromApp(at, size, type, protect);
   memory = VirtualAllocFromApp(at, size, type, (protect & PAGE_EXECUTE) ? PAGE_READONLY : PAGE_READWRITE);
   if (memory != NULL && (type & MEM_COMMIT) && !VirtualProtectFromApp(memory, size, protect, &old))
   {
      VirtualFree(memory, 0, MEM_RELEASE);
      return NULL;
   }
   return memory;
}

/* A view at an address of its choosing, as MapViewOfFileEx gives one. */
static __inline LPVOID arara_map_view(HANDLE file, DWORD access, DWORD high, DWORD low, SIZE_T size, LPVOID at)
{
   const ULONG64 offset = ((ULONG64)high << 32) | low;
   ULONG protect;
   if (at == NULL)
      return MapViewOfFileFromApp(file, access, offset, size);
   if (access & FILE_MAP_EXECUTE)
      protect = (access & FILE_MAP_WRITE) ? PAGE_EXECUTE_READWRITE : PAGE_EXECUTE_READ;
   else
      protect = (access & FILE_MAP_WRITE) ? PAGE_READWRITE : PAGE_READONLY;
   return MapViewOfFile3FromApp(file, GetCurrentProcess(), at, offset, size, 0, protect, NULL, 0);
}

#define VirtualAlloc arara_virtual_alloc
#define VirtualProtect VirtualProtectFromApp
#undef CreateFileMapping
#define CreateFileMapping(file, security, protect, high, low, name) \
   CreateFileMappingFromApp((file), (security), (protect), ((ULONG64)(high) << 32) | (DWORD)(low), (name))
#define MapViewOfFileEx arara_map_view
/* A NAOMI romset's pieces, opened by their UTF-8 names as CreateFileA would. */
static __inline HANDLE arara_create_file(const char *name, DWORD access, DWORD share, DWORD disposition)
{
   WCHAR wide[MAX_PATH * 2];
   if (!MultiByteToWideChar(CP_UTF8, 0, name, -1, wide, (int)(sizeof(wide) / sizeof(wide[0]))))
      return INVALID_HANDLE_VALUE;
   return CreateFile2FromAppW(wide, access, share, disposition, NULL);
}
#undef CreateFile
#define CreateFile(name, access, share, security, disposition, flags, model) \
   arara_create_file((name), (access), (share), (disposition))

/* Only to find D3DCompile when the frontend gives none: Arara gives it. */
#define LoadLibraryA(name) ((HMODULE)NULL)
#endif
#endif
/* Read once before the core's own headers: sh4_if.h names registers with one-letter macros (r, sr)
 * that the inline functions here would otherwise expand. */
#include <compat/intrinsics.h>
#ifdef _MSC_VER
#include <string.h>
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
#endif
