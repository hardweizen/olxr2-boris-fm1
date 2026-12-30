/* SPDX-License-Identifier: GPL-3.0-only
 * Force-included before every LXR source for the FM-1 itself. The few STM32 registers that the LXR still touches are
 * small objects in memory; any other one stops the build (fm1_noSuchRegister). */
#ifndef FM1_DEVICE_SHIM_H
#define FM1_DEVICE_SHIM_H
#define FIRMWARE_NAME "OLXR2+boris"
#include "../src/cortex.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
/* the FM-1's FPU has single precision only, and double would be far too slow. (Constants: -cl-single-precision-constant) */
#define double float

#undef PERIPH_BASE
#define PERIPH_BASE fm1_noSuchRegister
#undef AHB2PERIPH_BASE
#define AHB2PERIPH_BASE fm1_noSuchRegister

extern GPIO_TypeDef fm1_gpio[5];
extern EXTI_TypeDef fm1_exti;
extern FLASH_TypeDef fm1_flash;
extern FPU_Type fm1_fpu;
#undef GPIOA
#undef GPIOB
#undef GPIOC
#undef GPIOD
#undef GPIOE
#define GPIOA (&fm1_gpio[0])
#define GPIOB (&fm1_gpio[1])
#define GPIOC (&fm1_gpio[2])
#define GPIOD (&fm1_gpio[3])
#define GPIOE (&fm1_gpio[4])
extern TIM_TypeDef fm1_tim2;
#undef TIM2
#define TIM2 (&fm1_tim2)
extern USART_TypeDef fm1_usart3;
#undef USART3
#define USART3 (&fm1_usart3)
#undef EXTI
#define EXTI (&fm1_exti)
#undef FLASH
#define FLASH (&fm1_flash)
#undef FPU
#define FPU (&fm1_fpu)
/* the cycle counter of the CPU meter: the FM-1's clock, in cycles of the LXR's 216 MHz, so that its percentages are right */
DWT_Type* fm1_dwt(void);
#undef DWT
#define DWT fm1_dwt()

/* platform.c: 0 on the first core, 1 on the second */
uint32_t app_core(void);
uint32_t app_ticks24(void);
/* time what costs time, see src/fm1_load.c */
#include "../src/fm1.h"
#define FM1_TIMED(what, call) do { const uint32_t timed = app_ticks24(); call; fm1_loadAdd(what, app_ticks24() - timed); } while(0)

/* (uint32_t)x as the STM32 does it: a negative number is 0, a too large one the largest */
static inline uint32_t fm1_toUnsigned(float x)
{
	return x >= 4294967040.f ? 0xFFFFFFFFu : x > 0.f ? (uint32_t)x : 0;
}

/* the five wavetables, as if the LXR had loaded them into its flash (prepare.py) */
#include "Soundengine/SampleMemory.h"
extern const uint32_t fm1_waveFlash[];
#undef SAMPLE_MEMORY_BASE
#define SAMPLE_MEMORY_BASE ((uint32_t)(uintptr_t)fm1_waveFlash)
#endif
