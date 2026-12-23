// SPDX-License-Identifier: GPL-3.0-or-later
// POSIX's <unistd.h> for the cores built with MSVC's CRT: what the CRT has in its place.
#pragma once
#ifndef _WIN32
#include_next <unistd.h> // Only for trying a recipe on a computer.
#else
#include <io.h>
#include <process.h>
#include <direct.h>
#include <BaseTsd.h>
#ifndef _SSIZE_T_DEFINED
#define _SSIZE_T_DEFINED
typedef SSIZE_T ssize_t;
#endif
#endif
