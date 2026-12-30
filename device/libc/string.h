/* SPDX-License-Identifier: GPL-3.0-only
 * The part of <string.h> that the LXR uses. mem*: felucca-bsp's libc.c and device/libc.c. The names have a prefix, so
 * that they don't get in the way of a real C library in the simulator. */
#ifndef FM1_STRING_H
#define FM1_STRING_H
#include <stddef.h>
void* memcpy(void* to, const void* from, size_t num);
void* memset(void* to, int c, size_t num);
/* small ones without a call, although fm1-base compiles with -fno-builtin */
#define memcpy(to, from, num)	__builtin_memcpy(to, from, num)
#define memset(to, c, num)	__builtin_memset(to, c, num)
int memcmp(const void* a, const void* b, size_t num);
#define memmove	fm1_memmove
#define memchr	fm1_memchr
#define strlen	fm1_strlen
#define strcmp	fm1_strcmp
#define strncmp	fm1_strncmp
#define strcasecmp	fm1_strcasecmp
#define strcpy	fm1_strcpy
#define strncpy	fm1_strncpy
#define strcat	fm1_strcat
#define strncat	fm1_strncat
#define strchr	fm1_strchr
#define strrchr	fm1_strrchr
void* memmove(void* to, const void* from, size_t num);
void* memchr(const void* s, int c, size_t num);
size_t strlen(const char* s);
int strcmp(const char* a, const char* b);
int strncmp(const char* a, const char* b, size_t num);
int strcasecmp(const char* a, const char* b);
char* strcpy(char* to, const char* from);
char* strncpy(char* to, const char* from, size_t num);
char* strcat(char* to, const char* from);
char* strncat(char* to, const char* from, size_t num);
char* strchr(const char* s, int c);
char* strrchr(const char* s, int c);
#endif
