/*
 * The part of a C library that the LXR's firmware needs and the FM-1's toolchain doesn't have.
 *
 * Copyright (C) 2026 OLXR2+boris contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <math.h>

void* memmove(void* to, const void* from, size_t num)
{
	uint8_t* t = to;
	const uint8_t* f = from;
	if(t <= f || t >= f + num)
		return memcpy(to, from, num);
	while(num--)
		t[num] = f[num];
	return to;
}
void* memchr(const void* s, int c, size_t num)
{
	for(const uint8_t* p=s;num--;p++)
		if(*p == (uint8_t)c)
			return (void*)p;
	return NULL;
}
size_t strlen(const char* s)
{
	const char* p = s;
	while(*p)
		p++;
	return (size_t)(p - s);
}
int strncmp(const char* a, const char* b, size_t num)
{
	for(;num;num--, a++, b++)
		if(*a != *b || !*a)
			return (uint8_t)*a - (uint8_t)*b;
	return 0;
}
int strcmp(const char* a, const char* b)	{ return strncmp(a, b, SIZE_MAX); }
int strcasecmp(const char* a, const char* b)
{
	while(*a && tolower((uint8_t)*a) == tolower((uint8_t)*b))
	{
		a++;
		b++;
	}
	return tolower((uint8_t)*a) - tolower((uint8_t)*b);
}
char* strcpy(char* to, const char* from)
{
	memcpy(to, from, strlen(from) + 1);
	return to;
}
char* strncpy(char* to, const char* from, size_t num)
{
	size_t i = 0;
	for(;i<num && from[i];i++)
		to[i] = from[i];
	for(;i<num;i++)
		to[i] = 0;
	return to;
}
char* strncat(char* to, const char* from, size_t num)
{
	char* t = to + strlen(to);
	while(num-- && *from)
		*t++ = *from++;
	*t = 0;
	return to;
}
char* strcat(char* to, const char* from)	{ return strncat(to, from, SIZE_MAX); }
char* strchr(const char* s, int c)
{
	for(;;s++)
	{
		if(*s == (char)c)
			return (char*)s;
		if(!*s)
			return NULL;
	}
}
char* strrchr(const char* s, int c)
{
	const char* found = NULL;
	for(;;s++)
	{
		if(*s == (char)c)
			found = s;
		if(!*s)
			return (char*)found;
	}
}
int atoi(const char* s)
{
	int value = 0;
	while(isspace(*s))
		s++;
	const int isNegative = *s == '-';
	if(*s == '-' || *s == '+')
		s++;
	while(isdigit(*s))
		value = value * 10 + *s++ - '0';
	return isNegative ? -value : value;
}

int snprintf(char* to, size_t size, const char* format, ...)
{
	size_t length = 0;
	#define PUT(c)	do { const char put_ = (c); if(length + 1 < size) to[length] = put_; length++; } while(0)
	va_list args;
	va_start(args, format);
	for(;*format;format++)
	{
		if(*format != '%')
		{
			PUT(*format);
			continue;
		}
		int isLeft = 0, isZero = 0, isPlus = 0, width = 0, precision = -1, isLong = 0;
		for(format++;;format++)
		{
			if(*format == '-') isLeft = 1;
			else if(*format == '0') isZero = 1;
			else if(*format == '+') isPlus = 1;
			else break;
		}
		while(isdigit(*format))
			width = width * 10 + *format++ - '0';
		if(*format == '.')
		{
			precision = 0;
			for(format++;isdigit(*format);format++)
				precision = precision * 10 + *format - '0';
		}
		while(*format == 'l' || *format == 'h' || *format == 'z')
			isLong |= *format++ == 'l';
		(void)isLong;		//int and long have the same size
		if(!*format)
			break;
		char digits[12];
		const char* text = digits;
		int num = 0;
		char sign = 0;
		switch(*format)
		{
		case 's':
			text = va_arg(args, const char*);
			while((precision < 0 || num < precision) && text[num])
				num++;
			isZero = 0;
			break;
		case 'c':
			digits[0] = (char)va_arg(args, int);
			num = 1;
			break;
		case 'd':
		case 'i':
		case 'u':
		case 'x':
		{
			uint32_t value = va_arg(args, uint32_t);
			const uint32_t base = *format == 'x' ? 16 : 10;
			if((*format == 'd' || *format == 'i') && (int32_t)value < 0)
			{
				sign = '-';
				value = 0 - value;
			}
			else if(isPlus)
				sign = '+';
			char* p = &digits[sizeof(digits)];
			do
				*--p = "0123456789abcdef"[value % base];
			while(value /= base);
			text = p;
			num = (int)(&digits[sizeof(digits)] - p);
			break;
		}
		default:
			digits[0] = *format;
			num = 1;
			break;
		}
		int pad = width - num - (sign != 0);
		if(!isLeft && !isZero)
			for(;pad > 0;pad--)
				PUT(' ');
		if(sign)
			PUT(sign);
		if(!isLeft)
			for(;pad > 0;pad--)
				PUT('0');
		for(int i=0;i<num;i++)
			PUT(text[i]);
		for(;pad > 0;pad--)
			PUT(' ');
	}
	va_end(args);
	if(size)
		to[length < size ? length : size - 1] = 0;
	return (int)length;
}

float fm1_atanf(float x)
{
	//to |x| <= tan(pi/8), then the polynomial of Cephes
	const float a = fabsf(x);
	float base = 0, r = a;
	if(a > 2.414213562f)
	{
		base = M_PI_2;
		r = -1.f / a;
	}
	else if(a > 0.4142135624f)
	{
		base = 0.785398163397448f;
		r = (a - 1.f) / (a + 1.f);
	}
	const float z = r * r;
	const float y = base + (((8.05374449538e-2f * z - 1.38776856032e-1f) * z + 1.99777106478e-1f) * z - 3.33329491539e-1f) * z * r + r;
	return x < 0 ? -y : y;
}
float fm1_atan2f(float y, float x)
{
	if(x == 0)
		return y > 0 ? M_PI_2 : y < 0 ? -M_PI_2 : 0;
	const float a = fm1_atanf(y / x);
	return x > 0 ? a : y >= 0 ? a + M_PI : a - M_PI;
}
float fm1_cbrtf(float x)
{
	const float a = fabsf(x);
	if(a < 1e-30f)
		return 0;
	const float y = fm_exp2f(fm_log2f(a) * (1.f / 3.f));
	return x < 0 ? -y : y;
}

#ifdef __PI32V2__
//what the compiler calls for 64 bit integers
int64_t __fixsfdi(float x)
{
	fm_bits_t b;
	b.f = x;
	const int32_t exponent = (int32_t)(b.u >> 23 & 0xFF) - 150;
	const uint64_t mantissa = (b.u & 0x7FFFFF) | 0x800000;
	if(exponent < -23)
		return 0;
	const uint64_t value = exponent > 39 ? (uint64_t)INT64_MAX : exponent >= 0 ? mantissa << exponent : mantissa >> -exponent;
	return b.i < 0 ? -(int64_t)value : (int64_t)value;
}
uint64_t __udivdi3(uint64_t a, uint64_t b)
{
	uint64_t quotient = 0, rest = 0;
	for(int i=63;i>=0;i--)
	{
		rest = rest << 1 | (a >> i & 1);
		if(rest >= b)
		{
			rest -= b;
			quotient |= (uint64_t)1 << i;
		}
	}
	return quotient;
}
#endif
