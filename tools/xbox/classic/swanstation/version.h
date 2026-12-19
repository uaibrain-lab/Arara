/* What SwanStation's build writes into version.h; the values come from the recipe's definitions. */
#pragma once
#ifndef GIT_VERSION
#define GIT_VERSION "unknown"
#endif
#ifndef GIT_HASH
#define GIT_HASH "unknown"
#endif
#ifndef BUILD_DATE
#define BUILD_DATE __DATE__ " " __TIME__
#endif
