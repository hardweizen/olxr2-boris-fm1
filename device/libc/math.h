/*
 * The LXR's maths on the FM-1: single precision only, from fm1-base's fastmath.h. "double" is float here (device/shim.h).
 *
 * Copyright (C) 2026 OLXR2+boris contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */
#ifndef FM1_MATH_H
#define FM1_MATH_H
#include "../../fm1-base/include/fastmath.h"
#define M_PI	3.14159265358979f
#define M_PI_2	1.57079632679490f
#define M_LN2	0.693147180559945f
#define NAN		__builtin_nanf("")
#define INFINITY	__builtin_inff()
#define HUGE_VALF	__builtin_inff()
static inline long fm1_lroundf(float x)	{ return (long)(x < 0 ? x - 0.5f : x + 0.5f); }
static inline float fm1_ceilf(float x)	{ return -fm_floorf(-x); }
static inline float fm1_truncf(float x)	{ return fm_fabsf(x) < 8388608.f ? (float)(int32_t)x : x; }
static inline float fm1_fmodf(float x, float y)	{ return x - y * fm1_truncf(x / y); }
static inline float fm1_powf(float x, float y)	{ return y == 0 ? 1.f : x <= 0 ? 0.f : fm_powf(x, y); }
static inline float fm1_logf(float x)	{ return fm_log2f(x) * FM_LN2; }
float fm1_atanf(float x);
float fm1_atan2f(float y, float x);
float fm1_cbrtf(float x);
#define sinf	fm_sinf
#define cosf	fm_cosf
#define tanf	fm_tanf
#define tanhf	fm_tanhf
#define expf	fm_expf
#define exp2f	fm_exp2f
#define powf	fm1_powf
#define log2f	fm_log2f
#define logf	fm1_logf
#define log10f(x)	(fm_log2f(x) * 0.301029995663981f)
#define sqrtf	fm_sqrtf
#define fabsf	fm_fabsf
#define floorf	fm_floorf
#define fminf	fm_minf
#define fmaxf	fm_maxf
#define ceilf	fm1_ceilf
#define truncf	fm1_truncf
#define roundf(x)	((float)fm1_lroundf(x))
#define rintf	roundf
#define lroundf	fm1_lroundf
#define lrintf	fm1_lroundf
#define fmodf	fm1_fmodf
#define atanf	fm1_atanf
#define atan2f	fm1_atan2f
#define cbrtf	fm1_cbrtf
#define fmaf(a, b, c)	((float)(a) * (float)(b) + (float)(c))
//the names for double
#define sin		sinf
#define cos		cosf
#define tan		tanf
#define tanh	tanhf
#define exp		expf
#define pow		powf
#define log		logf
#define sqrt	sqrtf
#define fabs	fabsf
#define floor	floorf
#define fmin	fminf
#define fmax	fmaxf
#define ceil	ceilf
#define round	roundf
#define fmod	fmodf
#define atan	atanf
#define fma		fmaf
#endif
