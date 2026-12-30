/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef FM1_STDLIB_H
#define FM1_STDLIB_H
#include <stddef.h>
#define atoi	fm1_atoi
int atoi(const char* s);
static inline int fm1_abs(int x)	{ return x < 0 ? -x : x; }
static inline long fm1_labs(long x)	{ return x < 0 ? -x : x; }
#define abs		fm1_abs
#define labs	fm1_labs
#endif
