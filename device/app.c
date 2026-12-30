/*
 * OLXR2+boris as an app of fm1-base: panel, display and sound of the FM-1 for the LXR in platform.c.
 * Part of fm1-base's unity build (device/unity.c, host/plat_host.c), after the platform.
 *
 * Copyright (C) 2026 OLXR2+boris contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "../src/fm1.h"
#include "lxr.h"

#define STRIP 48			/* rows drawn at once, APP_CANVAS_PX */
#define BLOCK_US (APP_BLOCK * 10000u / 441u)
/* the share of the time that the sound may take in the long run. Beyond it a block stays silent, so that the panel and
 * the display keep working and the FM-1 can still be updated */
#define MOST_US (BLOCK_US * 92u / 100u)

static volatile uint8_t isPanic;
static volatile uint32_t load_peakUs, load_gaps;

/* ---------------------------------------------------------------- sound --- */
static void midi_in(void)
{
	uint32_t pkt;
	int port;
	while(plat_midi_in(&pkt, &port))
		lxr_midiIn((pkt >> 8) & 0xFFu, (pkt >> 16) & 0x7Fu, (pkt >> 24) & 0x7Fu);
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
	static uint32_t owed;
	static uint32_t gain;
	const uint32_t start = plat_ticks24();
	uint32_t us;
	if(isPanic || owed >= MOST_US)
	{
		uint32_t i;
		for(i=0;i<2*n;i++)
			lr[i] = 0;
		owed = isPanic ? 0 : owed - MOST_US;
		load_gaps += !isPanic;
		return;
	}
	midi_in();
	/* MASTER in small steps */
	gain = (gain * 3u + master_q12 + (master_q12 > gain ? 3u : 0u)) / 4u;
	lxr_render(lr, n, gain);
	us = plat_ticks24() - start;
	lxr_addLoad(us / (n / 64u));
	us /= PLAT_TICKS_PER_US;
	if(us > load_peakUs)
		load_peakUs = us;
	owed += us;
	owed = owed > MOST_US ? owed - MOST_US : 0;
}

uint32_t app_ticks24(void)	{ return plat_ticks24(); }
uint32_t app_core(void)		{ return plat_core(); }
int app_core2Run(void (*job)(uint32_t), uint32_t arg)	{ return plat_cpu2_on() && plat_cpu2_run(job, arg); }
int app_core2Wait(void)		{ return plat_cpu2_wait() == 0; }

void app_midiOut(uint32_t status, uint32_t data1, uint32_t data2)
{
	uint32_t cin = status >> 4;
	if(status >= 0xF0u)
		cin = status >= 0xF8u ? 0xFu : status == 0xF2u ? 3u : status == 0xF1u || status == 0xF3u ? 2u : 5u;
	plat_midi_send(cin | status << 8 | data1 << 16 | data2 << 24, TO_USB);
}

void app_panic(void)	{ isPanic = 1; }

static uint32_t savedLight;

void app_init(void)
{
	lxr_init(plat_ticks24() * 2654435761u);
	{
		uint8_t light[2];
		if(plat_store_load(OBJ_LIGHT, light, sizeof(light)) == (int)sizeof(light) && light[0] - 1u < 16u && light[1] - 1u < 16u)
			lxr_setBrightness(light[0], light[1]);
		savedLight = lxr_brightness();
	}
	/* it calculates voices. Without it the first core does everything */
	plat_cpu2_set(1);
}

/* -------------------------------------------------------------- display --- */
static struct { char text[2][24]; uint32_t until; } say;
static int32_t strip_y;

void fm1_fill(int x, int y, int w, int h, uint16_t colour)
{
	y -= strip_y;
	if(y < STRIP && y + h > 0)
		cv_rect(x, y, w, h, colour);
}

static void draw(void)
{
	for(strip_y=0;strip_y<FM1_SCREEN;strip_y+=STRIP)
	{
		cv_begin(FM1_SCREEN, STRIP, C_BLACK);
		if(strip_y == 0 && say.until)
		{
			const int32_t x = cv_text(6, 6, &FONT_B, say.text[0], C_WHITE);
			cv_text(x + 8, 6, &FONT_B, say.text[1], C_WHITE);
		}
		else
			fm1_screenDraw();
		cv_blit(0, strip_y);
		app_input_only();
	}
}

void app_say(const char *a, const char *b)
{
	uint32_t i;
	for(i=0;i<23 && a && a[i];i++)
		say.text[0][i] = a[i];
	say.text[0][i] = 0;
	for(i=0;i<23 && b && b[i];i++)
		say.text[1][i] = b[i];
	say.text[1][i] = 0;
	say.until = plat_ms() + 1500u;
	draw();
}

/* ---------------------------------------------------------------- panel --- */
void app_input_only(void)
{
	static uint32_t buttons, keys;
	const uint32_t b = plat_buttons(), k = plat_keys();
	uint32_t i;
	/* released ones first: COPY and SHIFT must not hang over */
	for(i=0;i<NB;i++)
		if((b ^ buttons) >> i & 1u)
			lxr_button((uint8_t)i, (uint8_t)(b >> i & 1u));
	for(i=0;i<NKEYS;i++)
		if((k ^ keys) >> i & 1u)
			lxr_button((uint8_t)(FM1_KEY_0 + i), (uint8_t)(k >> i & 1u));
	buttons = b;
	keys = k;
	for(i=0;i<NE;i++)
	{
		int32_t e = plat_enc((int)i);
		if(e)
			lxr_encoder((uint8_t)i, (int8_t)(e > 100 ? 100 : e < -100 ? -100 : e));
	}
}

/* level 16: fully lit, the others glow. 15: an eighth of it. 14 to 1: a short pulse, 4 to 0.5 % */
static void show_lights(uint64_t lights, uint32_t level)
{
	static const uint16_t pulse[14] = { 500, 590, 690, 810, 950, 1110, 1300, 1530, 1800, 2110, 2480, 2910, 3410, 4000 };
	uint32_t buttons = (uint32_t)lights & ((1u << NB) - 1u);
	const uint32_t keys = (uint32_t)(lights >> FM1_KEY_0) & ((1u << NKEYS) - 1u);
	const uint32_t all = (1u << NB) - 1u, play = 1u << FM1_PLAY;
	const uint32_t green = lights >> FM1_REC & 1u ? 0u : LED_PLAY_GREEN;
	uint32_t glowing = all & ~buttons;
	/* PLAY is red while recording, else its green LED takes over */
	const uint32_t lit = green && buttons & play ? (buttons & ~play) | green : buttons;
	if(green && glowing & play)
		glowing = (glowing & ~play) | green;
	if(level >= 16u)
	{
		plat_dim_ns(3200);
		plat_lights(lit, keys, glowing, 0, 2);
		plat_lights_mid(0, 0);
	}
	else if(level == 15u)
	{
		/* (the middle level doesn't know PLAY's green LED) */
		plat_dim_ns(4000);
		plat_lights(0, 0, lit & green, 0, 2);
		plat_lights_mid(lit & all, keys);
	}
	else
	{
		plat_dim_ns(pulse[level ? level - 1u : 0u]);
		plat_lights(0, 0, lit, keys, 2);
		plat_lights_mid(0, 0);
	}
}

void app_ui_init(void)
{
	draw();
}

void app_frame(void)
{
	static uint32_t shown_at;
	static uint64_t shown;
	const uint32_t now = plat_ms();
	const uint64_t lights = lxr_lights();
	static uint32_t shownLight, light_at;
	const uint32_t light = lxr_brightness();
	app_input_only();
	if(lights != shown || light != shownLight)
	{
		if(light != shownLight)
		{
			/* 1..16: a quarter to full */
			plat_backlight(PLAT_BACKLIGHT_MIN + ((light & 0xFFu) - 1u) * (PLAT_BACKLIGHT_FULL - PLAT_BACKLIGHT_MIN) / 15u);
			light_at = now;
		}
		shown = lights;
		shownLight = light;
		show_lights(lights, light >> 8);
	}
	/* saving interrupts the sound for a moment: not while the sequencer runs */
	if(light != savedLight && now - light_at > 2000u && !(lights >> FM1_PLAY & 1u))
	{
		const uint8_t bytes[2] = { (uint8_t)light, (uint8_t)(light >> 8) };
		savedLight = light;
		plat_store_save(OBJ_LIGHT, bytes, sizeof(bytes));
	}
	if(now - shown_at >= 1000u)
	{
		/* the highest load of the last second */
		const uint32_t f = plat_lock();
		const uint32_t us = load_peakUs;
		load_peakUs = 0;
		lxr_setLoad((us * 100u + BLOCK_US / 2u) / BLOCK_US, load_gaps);
		plat_unlock(f);
		shown_at = now;
	}
	if(lxr_screenIsNew() || (say.until && now >= say.until))
	{
		if(now >= say.until)
			say.until = 0;
		draw();
		lxr_screenDone();
	}
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
	if(!strcmp(what, "gaps"))
		*got = (int)load_gaps;
	else if(!strcmp(what, "light"))
		*got = (int)(lxr_lights() >> FM1_PLAY & 1u);
	else
		return 0;
	return 1;
}
#endif
