/* SPDX-License-Identifier: GPL-3.0-only
 * Force-included before every LXR source: the STM32's registers are plain memory here, and the ARM
 * instructions the LXR firmware uses are C functions. The LXR sources themselves stay untouched. */
#ifndef FM1_WEB_SHIM_H
#define FM1_WEB_SHIM_H
#include "../src/cortex.h"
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
/* the flash sectors with the wavetables: an array too */
#include "Soundengine/SampleMemory.h"
extern uint8_t fm1_waveFlash[];
#undef SAMPLE_MEMORY_BASE
#define SAMPLE_MEMORY_BASE ((uint32_t)fm1_waveFlash)
#endif
