// SPDX-License-Identifier: GPL-3.0-or-later
// What SameBoy's C (bsnes' Super Game Boy) takes from a POSIX system and MSVC's headers lack.
#pragma once
#include <BaseTsd.h>
typedef SSIZE_T ssize_t;

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

// SameBoy logs through vasprintf, which the UCRT does not have.
static inline int vasprintf(char** out, const char* format, va_list args) {
  va_list copy;
  va_copy(copy, args);
  int length = _vscprintf(format, copy);
  va_end(copy);
  *out = NULL;
  if(length < 0) return -1;
  char* text = (char*)malloc((size_t)length + 1);
  if(!text) return -1;
  vsnprintf(text, (size_t)length + 1, format, args);
  *out = text;
  return length;
}
