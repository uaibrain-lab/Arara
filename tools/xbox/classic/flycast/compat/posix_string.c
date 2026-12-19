/* SPDX-License-Identifier: GPL-3.0-or-later */
/* What libretro-common's compat/posix_string.h names on MSVC (and clang-cl), whose source this
 * parallel-dc tree leaves out. */
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

int retro_strcasecmp__(const char *a, const char *b)
{
   for (;; a++, b++)
   {
      const int x = tolower((unsigned char)*a), y = tolower((unsigned char)*b);
      if (x != y || !x)
         return x - y;
   }
}

char *retro_strdup__(const char *orig)
{
   const size_t size = strlen(orig) + 1;
   char *copy = (char*)malloc(size);
   if (copy)
      memcpy(copy, orig, size);
   return copy;
}

char *retro_strtok_r__(char *str, const char *delim, char **saveptr)
{
   return strtok_s(str, delim, saveptr);
}
