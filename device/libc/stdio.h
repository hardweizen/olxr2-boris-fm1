/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef FM1_STDIO_H
#define FM1_STDIO_H
#include <stddef.h>
#define snprintf	fm1_snprintf
#define sprintf(to, ...)	fm1_snprintf((char*)(to), 0x7FFF, __VA_ARGS__)
#define printf(...)	((void)0)
/** %d %i %u %x %c %s %% with l, width, precision (%s), '-' and '0' */
int snprintf(char* to, size_t size, const char* format, ...);
#endif
