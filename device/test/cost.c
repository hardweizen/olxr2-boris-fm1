/* What engines and effects cost, in instructions of a PC, counted by callgrind: device/test/cost.sh
 * SPDX-License-Identifier: GPL-3.0-only */
#include <stdlib.h>
#include <stdlib.h>
#include <string.h>
#include "Preset/KitEngines.h"
#include "Soundengine/DSPAudio/VoiceSlot.h"
#include "Soundengine/DSPAudio/MasterFx.h"
#include "Soundengine/FxBus.h"
#include "Soundengine/DSPAudio/mixer.h"
#include "Soundengine/DSPAudio/DjFilter.h"
#include "menu/menu.h"
#include "../lxr.h"

uint32_t app_ticks24(void)	{ static uint32_t t; return t += 100; }
uint32_t app_lock(void)	{ return 0; }
void app_unlock(uint32_t was)	{ (void)was; }
void app_pump(void)	{}
uint32_t app_core(void)	{ return 0; }
int app_core2Run(void (*job)(uint32_t), uint32_t arg)	{ (void)job; (void)arg; return 0; }
int app_core2Wait(void)	{ return 0; }
const int32_t* app_usbIn(void)	{ return 0; }
int app_usbIsRecording(void)	{ return 0; }
void app_usbSend(const int32_t* frames, uint32_t n)	{ (void)frames; (void)n; }
void app_disk(uint8_t* buffer)	{ (void)buffer; }
int app_diskPoll(void)	{ return 0; }
int app_diskIsBusy(void)	{ return 0; }
const uint8_t* flashdisk_flash(uint32_t offset)	{ (void)offset; return 0; }	/* no disk */
int flashdisk_flashErase(uint32_t offset)	{ (void)offset; return 0; }
int flashdisk_flashWrite(uint32_t offset, const void* data, uint32_t size)	{ (void)offset; (void)data; (void)size; return 0; }
void app_midiOut(uint32_t a, uint32_t b, uint32_t c)	{ (void)a; (void)b; (void)c; }
void fm1_fill(int x, int y, int w, int h, uint16_t c)	{ (void)x; (void)y; (void)w; (void)h; (void)c; }
void __attribute__((noinline)) cost_measured(int32_t* lr)	{ lxr_render(lr, 256, 4096); }

int main(int argc, char** argv)
{
	static int32_t lr[512];
	const int engine = argc > 1 ? atoi(argv[1]) : ENGINE_MIDI;	/* of voice 1; -1: the kit as it is at the start */
	const char* const what = argc > 2 ? argv[2] : "";
	lxr_init(1);
	for(int v=0;v<6 && engine >= 0;v++)
		kitEngines_assign((uint8_t)v, v || engine < 0 ? ENGINE_MIDI : (uint8_t)engine);
	for(int i=0;i<(argc > 3 ? 0 : 100);i++)
		lxr_render(lr, 256, 4096);
	if(!strncmp(what, "fx", 2))
	{
		fxBus.fxType = (uint8_t)atoi(&what[2]);
		masterFx_set(MFX_SEND_FX1, 100);
	}
	if(!strcmp(what, "reverb"))
	{
		masterFx_set(MFX_SEND_RVB1, 100);
	}
	if(!strcmp(what, "comp"))
		masterFx_set(MFX_DUCK_LEVEL, 100);
	if(!strcmp(what, "eq"))
	{
		masterFx_set(MFX_EQ_LOW, 90);
		masterFx_set(MFX_EQ_MID, 40);
		masterFx_set(MFX_EQ_HIGH, 90);
	}
	if(!strcmp(what, "tape"))
	{
		masterFx_set(MFX_TAPE_SAT, 100);
		masterFx_set(MFX_TAPE_DRIVE, 100);
		masterFx_set(MFX_TAPE_BIAS, 40);
		masterFx_set(MFX_TAPE_LOSS, 60);
	}
	if(!strcmp(what, "dj"))
		djFilter_value = 100;
	for(int i=0;i<40;i++)
	{
		if(i % 20 == 0)
			for(int v=0;v<6;v++)
				if(engine < 0 || v == 0)
					slot_trigger((uint8_t)v, 100, 48);
		cost_measured(lr);
	}
	int32_t peak = 0;
	for(int i=0;i<512;i++) if(abs(lr[i]) > peak) peak = abs(lr[i]);
	return peak == 0;
}
