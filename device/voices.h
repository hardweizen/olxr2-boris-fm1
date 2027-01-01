/* The voices on both cores: a part of the LXR's mixer.c (prepare.py), just before mixer_calcNextSampleBlock().
 * What a voice writes belongs to it alone. Exceptions: the particle engine's diffuser (all particle voices stay together), the
 * buffers of Shard_calcSyncBlock() (one set for each core, prepare.py) and the random numbers (it doesn't matter who gets which).
 * SPDX-License-Identifier: GPL-3.0-only */
#include "lxr.h"

static int16_t voices_data[NUM_VOICE_SLOTS][OUTPUT_DMA_SIZE];
static uint32_t voices_cost[NUM_VOICE_SLOTS];		//ticks of the last blocks
extern uint32_t voices_waitTicks;

//bit n: voice n
static void voices_job(uint32_t voices)
{
	for(uint8_t v=0;v<NUM_VOICE_SLOTS;v++)
	{
		if(!(voices >> v & 1))
			continue;
		const uint32_t start = app_ticks24();
		mixer_calcVoiceSyncBlock(&voiceSlots[v], voices_data[v]);
		perfFx_shorten(v, voices_data[v], NULL);
		mixer_decimateBlock(v, voices_data[v]);
		const uint32_t ticks = app_ticks24() - start;
		//a more expensive block counts at once, a cheaper one slowly: a drum starts expensive
		voices_cost[v] = ticks > voices_cost[v] ? ticks : voices_cost[v] - (voices_cost[v] - ticks) / 8;
		fm1_loadAdd(FM1_LOAD_VOICE_1 + v, ticks);
	}
}

static uint32_t voices_ticksOf2;
static void voices_job2(uint32_t voices)
{
	const uint32_t start = app_ticks24();
	voices_job(voices);
	voices_ticksOf2 = app_ticks24() - start;
}

//calculates all voices except midi and stream, returns which
static uint32_t voices_calc(void)
{
	uint32_t open = 0, cost[2] = { 0, 0 }, voices[2] = { 0, 0 };
	for(uint8_t v=0;v<NUM_VOICE_SLOTS;v++)
		if(voiceSlots[v].engine != ENGINE_MIDI && voiceSlots[v].engine != ENGINE_STREAM)
			open |= 1u << v;
	const uint32_t all = open;
	//the most expensive one first, each to the core that has less to do
	while(open)
	{
		uint8_t next = 0xff;
		for(uint8_t v=0;v<NUM_VOICE_SLOTS;v++)
			if((open >> v & 1) && (next == 0xff || voices_cost[v] > voices_cost[next]))
				next = v;
		uint32_t group = 1u << next, sum = voices_cost[next];
		if(voiceSlots[next].engine == ENGINE_PARTICLE)
			for(uint8_t v=0;v<NUM_VOICE_SLOTS;v++)
				if(v != next && (open >> v & 1) && voiceSlots[v].engine == ENGINE_PARTICLE)
				{
					group |= 1u << v;
					sum += voices_cost[v];
				}
		const uint8_t core = cost[1] < cost[0];
		voices[core] |= group;
		cost[core] += sum;
		open &= ~group;
	}
	voices_ticksOf2 = 0;
	const uint8_t isShared = voices[1] && app_core2Run(voices_job2, voices[1]);
	voices_job(voices[0]);
	if(isShared)
	{
		const uint32_t start = app_ticks24();
		const uint8_t isDone = app_core2Wait() != 0;
		voices_waitTicks += app_ticks24() - start;
		if(isDone)
		{
			fm1_loadAdd(FM1_LOAD_CORE_2, voices_ticksOf2);
			return all;
		}
	}
	voices_job(voices[1]);
	return all;
}

//what the effects cost
#define masterComp_duck(a, b)	FM1_TIMED(FM1_LOAD_COMP, masterComp_duck(a, b))
#define masterTape_process(a, b)	FM1_TIMED(FM1_LOAD_TAPE, masterTape_process(a, b))
#define masterEq_process(a, b)	FM1_TIMED(FM1_LOAD_EQ, masterEq_process(a, b))
#define djFilter_process(a, b)	voices_djFilter(a, b)
static uint8_t voices_djFilter(int32_t* mix, int32_t* mix2)
{
	uint8_t isOn;
	FM1_TIMED(FM1_LOAD_DJ, isOn = (djFilter_process)(mix, mix2));
	return isOn;
}
