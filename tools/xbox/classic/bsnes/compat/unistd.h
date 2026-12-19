// SPDX-License-Identifier: GPL-3.0-or-later
// The little of <unistd.h> that nall uses on Windows (it is built with MinGW, which has one), from
// Microsoft's C library.
#pragma once
#include <BaseTsd.h>
#include <direct.h>
#include <io.h>
#include <process.h>
#include <stdlib.h>
typedef SSIZE_T ssize_t;
#ifndef R_OK
#define R_OK 4
#define W_OK 2
#define X_OK 0
#define F_OK 0
#endif
