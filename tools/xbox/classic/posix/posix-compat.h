// SPDX-License-Identifier: GPL-3.0-or-later
// Forced on every file of a core that calls a few POSIX functions MSVC's CRT names otherwise.
#pragma once
#include <string.h>
#include <time.h>
#ifndef strcasecmp
#define strcasecmp _stricmp
#endif
#ifndef strncasecmp
#define strncasecmp _strnicmp
#endif
#ifdef __cplusplus
extern "C++" {
inline struct tm* localtime_r(const time_t* time, struct tm* out) { return localtime_s(out, time) ? nullptr : out; }
inline struct tm* gmtime_r(const time_t* time, struct tm* out) { return gmtime_s(out, time) ? nullptr : out; }
}
#else
static __inline struct tm* localtime_r(const time_t* time, struct tm* out) { return localtime_s(out, time) ? 0 : out; }
static __inline struct tm* gmtime_r(const time_t* time, struct tm* out) { return gmtime_s(out, time) ? 0 : out; }
#endif
