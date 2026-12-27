/* SPDX-License-Identifier: GPL-3.0-only
 * Force-included before every LXR source: the STM32's registers are plain memory here, and the ARM
 * instructions the LXR firmware uses are C functions. The LXR sources themselves stay untouched. */
#ifndef FM1_WEB_SHIM_H
#define FM1_WEB_SHIM_H
#include <stdint.h>
/* section names of the STM32 (.dtcm, .itcm_text ...) mean nothing here */
#define FM1_NO_ASM 1
/* the real header's inline assembly is ARM's: this one takes its place (include guard) */
#define __CMSIS_GCC_H
#define __ASM(...)
#ifndef __STATIC_INLINE
#define __STATIC_INLINE static inline
#endif
#define __STATIC_FORCEINLINE static inline
#define __INLINE inline
#define __NO_RETURN __attribute__((__noreturn__))
#define __USED __attribute__((used))
#define __WEAK __attribute__((weak))
#define __PACKED __attribute__((packed, aligned(1)))
#define __PACKED_STRUCT struct __attribute__((packed, aligned(1)))
#define __ALIGNED(x) __attribute__((aligned(x)))
#define __RESTRICT __restrict
#define __UNALIGNED_UINT32_READ(p) (*(const uint32_t*)(p))
static inline int32_t fm1_sat(int64_t v, int bits)
{
	const int64_t max = ((int64_t)1 << (bits - 1)) - 1, min = -((int64_t)1 << (bits - 1));
	return (int32_t)(v > max ? max : (v < min ? min : v));
}
static inline uint32_t fm1_usat(int64_t v, int bits)
{
	const int64_t max = ((int64_t)1 << bits) - 1;
	return (uint32_t)(v > max ? max : (v < 0 ? 0 : v));
}
#define __SSAT(v, bits) fm1_sat((int32_t)(v), (bits))
#define __USAT(v, bits) fm1_usat((int32_t)(v), (bits))
static inline uint32_t __QADD16(uint32_t a, uint32_t b)
{
	return (uint16_t)fm1_sat((int16_t)a + (int16_t)b, 16) | ((uint32_t)(uint16_t)fm1_sat((int16_t)(a >> 16) + (int16_t)(b >> 16), 16) << 16);
}
static inline uint32_t __QSUB16(uint32_t a, uint32_t b)
{
	return (uint16_t)fm1_sat((int16_t)a - (int16_t)b, 16) | ((uint32_t)(uint16_t)fm1_sat((int16_t)(a >> 16) - (int16_t)(b >> 16), 16) << 16);
}
static inline int32_t __QADD(int32_t a, int32_t b) { return fm1_sat((int64_t)a + b, 32); }
static inline int32_t __QSUB(int32_t a, int32_t b) { return fm1_sat((int64_t)a - b, 32); }
#define __PKHBT(a, b, s) ((((uint32_t)(a)) & 0xFFFFu) | ((((uint32_t)(b)) << (s)) & 0xFFFF0000u))
#define __PKHTB(a, b, s) ((((uint32_t)(a)) & 0xFFFF0000u) | ((((uint32_t)(b)) >> (s)) & 0xFFFFu))
static inline uint8_t __CLZ(uint32_t v) { return v ? (uint8_t)__builtin_clz(v) : 32; }
static inline uint32_t __RBIT(uint32_t v) { uint32_t r = 0; for(int i = 0; i < 32; i++, v >>= 1) r = (r << 1) | (v & 1); return r; }
static inline uint32_t __REV(uint32_t v) { return __builtin_bswap32(v); }
static inline uint32_t __REV16(uint32_t v) { return ((v & 0xFF00FF00u) >> 8) | ((v & 0x00FF00FFu) << 8); }
static inline uint32_t __get_APSR(void) { return 0; }
static inline uint32_t __get_IPSR(void) { return 0; }
static inline uint32_t __get_PRIMASK(void) { return 0; }
static inline uint32_t __get_BASEPRI(void) { return 0; }
static inline void __set_BASEPRI(uint32_t v) { (void)v; }
static inline void __set_PRIMASK(uint32_t v) { (void)v; }
static inline uint32_t __get_FPSCR(void) { return 0; }
static inline void __set_FPSCR(uint32_t v) { (void)v; }
static inline uint32_t __get_MSP(void) { return 0; }
static inline void __disable_irq(void) {}
static inline void __enable_irq(void) {}
static inline void __DSB(void) {}
static inline void __ISB(void) {}
static inline void __DMB(void) {}
static inline void __NOP(void) {}
static inline void __WFI(void) {}
#define __BKPT(x)
static inline uint32_t __LDREXW(volatile uint32_t* p) { return *p; }
static inline uint32_t __STREXW(uint32_t v, volatile uint32_t* p) { *p = v; return 0; }
static inline void __CLREX(void) {}
#include "stm32f7xx.h"
/* registers: memory */
extern uint8_t fm1_periph[], fm1_ahb2[], fm1_core[];
#undef PERIPH_BASE
#define PERIPH_BASE ((uint32_t)fm1_periph)
#undef AHB2PERIPH_BASE
#define AHB2PERIPH_BASE ((uint32_t)fm1_ahb2)
#undef SCS_BASE
#define SCS_BASE ((uint32_t)&fm1_core[0xE000])
#undef DWT_BASE
#define DWT_BASE ((uint32_t)&fm1_core[0x1000])
#undef CoreDebug_BASE
#define CoreDebug_BASE ((uint32_t)&fm1_core[0xEDF0])
/* no cache. (The header's own functions still have the addresses of the real registers) */
#define SCB_InvalidateDCache_by_Addr(address, size) ((void)(address), (void)(size))
#define SCB_CleanDCache_by_Addr(address, size) ((void)(address), (void)(size))
#define SCB_CleanInvalidateDCache_by_Addr(address, size) ((void)(address), (void)(size))
/* the flash sectors with the wavetables: an array too */
#include "Soundengine/SampleMemory.h"
extern uint8_t fm1_waveFlash[];
#undef SAMPLE_MEMORY_BASE
#define SAMPLE_MEMORY_BASE ((uint32_t)fm1_waveFlash)
#endif
