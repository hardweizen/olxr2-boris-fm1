/*
 * What costs how much time: measured while playing, shown on the pages of SHIFT + PROJECT. Only on the device (CPU_METER).
 *
 * Copyright (C) 2026 OLXR2+boris contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "fm1.h"
#include <stdio.h>
#include <string.h>

char fm1_loadText[FM1_LOAD_ROWS][20];

#if CPU_METER
#include "Preset/KitEngines.h"
#include "Soundengine/DSPAudio/VoiceSlot.h"
#include "menu/menu.h"

//the longest time for one block: in the last second (now collected, shown), and since the start
static uint32_t now[FM1_LOAD_NUM], shown[FM1_LOAD_NUM], most[FM1_LOAD_NUM], mostOfEngine[NUM_ENGINES];

//voices come from both cores, but each one from only one of them at a time
void fm1_loadAdd(const uint8_t what, const uint32_t ticks)
{
	if(ticks > now[what])
		now[what] = ticks;
	if(what < NUM_VOICE_SLOTS)
	{
		const uint8_t engine = voiceSlots[what].engine;
		if(engine < NUM_ENGINES && ticks > mostOfEngine[engine])
			mostOfEngine[engine] = ticks;
	}
}

void fm1_loadReset(void)
{
	memset(most, 0, sizeof(most));
	memset(mostOfEngine, 0, sizeof(mostOfEngine));
}

static void load_row(const uint8_t row, const char* name, const uint32_t ticks, const uint8_t isPrecise)
{
	char text[32], value[12];
	const uint32_t tenths = (ticks * 1000u + FM1_BLOCK_TICKS / 2) / FM1_BLOCK_TICKS;
	if(ticks == 0)
		strcpy(value, "-");
	else if(isPrecise)
		snprintf(value, sizeof(value), "%u.%u%%", (unsigned)(tenths / 10 % 1000), (unsigned)(tenths % 10));
	else
		snprintf(value, sizeof(value), "%u%%", (unsigned)((tenths + 5) / 10 % 1000));
	snprintf(text, sizeof(text), "%-13.13s%6.6s", name, value);
	memcpy(fm1_loadText[row], text, 19);
}

void fm1_loadShow(const uint8_t page)
{
	for(uint8_t i=0;i<FM1_LOAD_NUM;i++)
	{
		shown[i] = now[i];
		if(now[i] > most[i])
			most[i] = now[i];
		now[i] = 0;
	}
	for(uint8_t i=0;i<2;i++)
	{
		const uint32_t percent = (shown[FM1_LOAD_CORE_1 + i] * 100u + FM1_BLOCK_TICKS / 2) / FM1_BLOCK_TICKS;
		fm1_shownCores[i] = (uint8_t)(percent > 99 ? 99 : percent);
	}
	if(!fm1_shownCores[0])
		fm1_shownCores[0] = 1;
	memset(fm1_loadText, ' ', sizeof(fm1_loadText));
	uint8_t row = 0;
	if(page == 1)
	{
		load_row(row++, "CORE 1", shown[FM1_LOAD_CORE_1], 0);
		load_row(row++, "CORE 2", shown[FM1_LOAD_CORE_2], 0);
		for(uint8_t v=0;v<NUM_VOICE_SLOTS;v++)
		{
			char name[24];
			snprintf(name, sizeof(name), "%u %s", v + 1, kitEngines_info[voiceSlots[v].engine].name);
			load_row(row++, name, shown[v], 0);
		}
		load_row(row++, "effects", shown[FM1_LOAD_EFFECTS], 0);
		load_row(row++, "late blocks", 0, 0);
		snprintf(&fm1_loadText[row - 1][13], 7, "%6u", (unsigned)(fm1_loadGaps % 1000000u));
		fm1_loadText[row - 1][19] = ' ';
	}
	else if(page == 2)
	{
		for(uint8_t e=0;e<NUM_ENGINES && row<FM1_LOAD_ROWS;e++)
			if(e != ENGINE_MIDI && e != ENGINE_STREAM && e != ENGINE_REMOVED && e != ENGINE_RESERVED)
				load_row(row++, kitEngines_info[e].name, mostOfEngine[e], 1);
	}
	else
	{
		static const char* const names[] = { "compressor", "EQ", "reverb", "DJ filter", "FX distortion", "FX ring", "FX compressor", "FX delay", "FX spiral", "FX tape" };
		for(uint8_t i=0;i<sizeof(names)/sizeof(names[0]);i++)
			load_row(row++, names[i], most[FM1_LOAD_COMP + i], 1);
	}
}
#endif
