// SPDX-License-Identifier: GPL-3.0-or-later
// POSIX's <strings.h> for the cores built with MSVC's CRT: the case-blind comparisons.
#pragma once
#ifndef _WIN32
#include_next <strings.h> // Only for trying a recipe on a computer.
#else
#include <string.h>
#ifndef strcasecmp
#define strcasecmp _stricmp
#endif
#ifndef strncasecmp
#define strncasecmp _strnicmp
#endif
#endif
