/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef FM1_CTYPE_H
#define FM1_CTYPE_H
static inline int fm1_islower(int c)	{ return c >= 'a' && c <= 'z'; }
static inline int fm1_isupper(int c)	{ return c >= 'A' && c <= 'Z'; }
static inline int fm1_isdigit(int c)	{ return c >= '0' && c <= '9'; }
#define islower	fm1_islower
#define isupper	fm1_isupper
#define isdigit	fm1_isdigit
#define isalpha(c)	(fm1_islower(c) || fm1_isupper(c))
#define isalnum(c)	(isalpha(c) || fm1_isdigit(c))
#define isspace(c)	((c) == ' ' || ((c) >= 9 && (c) <= 13))
#define isprint(c)	((c) >= 32 && (c) < 127)
static inline int fm1_toupper(int c)	{ return fm1_islower(c) ? c - 32 : c; }
static inline int fm1_tolower(int c)	{ return fm1_isupper(c) ? c + 32 : c; }
#define toupper	fm1_toupper
#define tolower	fm1_tolower
#endif
