/*
 * OLXR2+boris as an app of fm1-base: panel, display and sound of the FM-1 for the LXR in platform.c.
 * Part of fm1-base's unity build (device/unity.c, host/plat_host.c), after the platform.
 *
 * Copyright (C) 2026 OLXR2+boris contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "../src/fm1.h"
#include "lxr.h"
#include "flashdisk.h"
#include "build/port/src/fm1_version.h"
#include "../src/fm1_files.h"

#define STRIP 24			/* rows drawn at once, APP_CANVAS_PX */
#define BLOCK_US (APP_BLOCK * 10000u / 441u)
/* the share of the time that the sound may take in the long run. Beyond it a block stays silent, so that the panel and
 * the display keep working and the FM-1 can still be updated */
#define MOST_US (BLOCK_US * 92u / 100u)

static volatile uint8_t isPanic;
static volatile uint8_t isStarted;		/* app_init() is done */
static volatile uint32_t load_gaps;
#ifdef PLAT_HOST
static uint8_t load_isOn;
#endif

/* ---------------------------------------------------------------- sound --- */
static void midi_in(void)
{
	uint32_t pkt;
	int port;
	while(plat_midi_in(&pkt, &port))
		lxr_midiIn((pkt >> 8) & 0xFFu, (pkt >> 16) & 0x7Fu, (pkt >> 24) & 0x7Fu);
}

static uint32_t usb_sent;			/* frames of this block that went to the computer */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
	static uint32_t owed;
	static uint32_t gain;
	const uint32_t start = plat_ticks24();
	uint32_t us;
#ifdef PLAT_HOST
	load_isOn = 1;
#endif
	if(isPanic || !isStarted || owed >= MOST_US)
	{
		uint32_t i;
		for(i=0;i<2*n;i++)
			lr[i] = 0;
		load_gaps += owed >= MOST_US;
		owed = owed >= MOST_US ? owed - MOST_US : 0;
		return;
	}
	usb_sent = 0;
	midi_in();
	/* MASTER in small steps */
	gain = (gain * 3u + master_q12 + (master_q12 > gain ? 3u : 0u)) / 4u;
	lxr_render(lr, n, gain);
	us = plat_ticks24() - start;
	lxr_addLoad(us / (n / 64u));
	us /= PLAT_TICKS_PER_US;
	owed += us;
	owed = owed > MOST_US ? owed - MOST_US : 0;
}

/* USB audio. The platform wants the 8 channels of the whole block at its end: 8 KB, and with much to calculate too late for its
 * buffer. So the LXR's blocks go there one by one, as soon as they are ready, and app_usb_capture() has nothing left to give */
#ifdef PLAT_HOST
static int32_t usb_block[8 * APP_BLOCK];
const int32_t *app_usbIn(void)	{ return plat_usb_audio_in(); }
void app_usbSend(const int32_t *frames, uint32_t n)
{
	if(usb_sent + n <= APP_BLOCK)
		memcpy(&usb_block[8 * usb_sent], frames, 8 * n * sizeof(*frames));
	usb_sent += n;
}
const int32_t *app_usb_capture(const int32_t *lr, uint32_t n)
{
	(void)lr;
	if(usb_sent < n)
		memset(&usb_block[8 * usb_sent], 0, 8 * (n - usb_sent) * sizeof(*usb_block));
	usb_sent = 0;
	return usb_block;
}
#else
const int32_t *app_usbIn(void)	{ return uo.go ? plat_usb_audio_in() : 0; }
void app_usbSend(const int32_t *frames, uint32_t n)
{
	uac_tap(frames, n);
	usb_sent += n;
}
const int32_t *app_usb_capture(const int32_t *lr, uint32_t n)
{
	(void)lr;
	if(usb_sent < n)
		uac_tap(0, n - usb_sent);
	usb_sent = 0;
	uac.feed = 0;		/* the platform's own uac_tap() after this does nothing (uac_render_start() sets it for each block) */
	return 0;
}
#endif
int app_usbIsRecording(void)	{ return plat_usb_audio_rec(); }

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
uint32_t app_lock(void)		{ return plat_lock(); }
void app_unlock(uint32_t was)	{ plat_unlock(was); }

/* ---------------------------------------------------------------- flash --- */
const uint8_t *flashdisk_flash(uint32_t offset)	{ return plat_data(FLASHDISK_START + offset); }
/* the flash stops the interrupts, and with them the scan of the lights: the column that is on would flash up. So they are off
 * meanwhile, and stay off when a lot is written (a project). Not while the sequencer runs: it is played with them */
static struct { uint32_t at, num; uint8_t isDark; } flash;
static uint32_t flash_begin(const uint32_t weight)
{
	const uint32_t now = plat_ms();
	uint32_t was;
	flash.num = now - flash.at > 100u ? weight : flash.num + weight;
	flash.at = now;
	if(flash.num > 12u && !flash.isDark && !lxr_isPlaying())
	{
		flash.isDark = 1;
		plat_lights(0, 0, 0, 0, 0);
		plat_lights_mid(0, 0);
	}
	was = plat_lock();
#ifndef PLAT_HOST
	fm1__led_lines(0);
#endif
	return was;
}
int flashdisk_flashErase(uint32_t offset)
{
	const uint32_t was = flash_begin(20u);
	const int ok = plat_data_erase(FLASHDISK_START + offset) == 0;
	plat_unlock(was);
	flash.at = plat_ms();
	return ok;
}
/* writing stops both cores for up to a millisecond or two: while the sequencer runs, only right after a block of sound is
 * ready, and one page for each */
int flashdisk_flashWrite(uint32_t offset, const void *data, uint32_t size)
{
	static uint8_t page[256];
	const uint8_t *from = data;
	while(size)
	{
		uint32_t n = 256u - offset % 256u, i, was;
		int ok;
		n = n > size ? size : n;
#ifndef PLAT_HOST
		fm1_wdt_feed();
		if(lxr_isPlaying())
		{
			const uint32_t count = lxr_renderCount, start = plat_ticks24();
			while(count == lxr_renderCount && plat_ticks24() - start < 2u * BLOCK_US * PLAT_TICKS_PER_US)
				;
		}
#endif
		for(i=0;i<n;i++)
			page[i] = from[i];
		was = flash_begin(1u);
		ok = plat_data_write(FLASHDISK_START + offset, page, n) == 0;
		plat_unlock(was);
		if(!ok)
			return 0;
		offset += n;
		from += n;
		size -= n;
	}
	return 1;
}

/* ------------------------------------------------------ memory to USB --- */
static uint8_t *disk_buffer;
static uint32_t polls;		/* since it began (the simulator) */
static const uint8_t *disk_read(uint32_t sector)	{ return flashdisk_read(sector, disk_buffer) ? disk_buffer : 0; }
static int disk_write(uint32_t sector, const uint8_t *data)	{ return flashdisk_write(sector, data) ? 0 : -1; }
static const plat_disk_t disk = { .blocks = FLASHDISK_SECTORS, .read = disk_read, .write = disk_write, .vendor = "OLXR2",
		.product = "FM-1 memory", .read_fails = 1 };
void app_disk(uint8_t *buffer)
{
	polls = 0;
	disk_buffer = buffer ? buffer : disk_buffer;
	plat_disk_mode(buffer ? &disk : 0);
#ifndef PLAT_HOST
	usb_retry_ms = fm1_ms;		/* a second away from the bus: the computer must notice it */
#endif
}
int app_diskIsBusy(void)	{ return plat_disk_idle_ms() < 100u; }
#ifndef PLAT_HOST
int app_diskPoll(void)
{
	int state;
	/* the platform's main loop stands still meanwhile: its part that signs on to the computer again, as the drive */
	fm1_wdt_feed();
	usb_retry(fm1_ms);
	state = plat_disk_poll();
	app_input_only();		/* PUSH */
	return state == PLAT_DISK_EJECTED ? APP_DISK_EJECTED : state == PLAT_DISK_MOUNTED ? APP_DISK_CONNECTED : APP_DISK_WAITING;
}
#else
/* the simulator's computer: FM1_DISK_COMMAND changes a file with the disk's content ($IMAGE), then it ejects the disk */
int app_diskPoll(void)
{
	static uint8_t old[FLASHDISK_SECTORS][FLASHDISK_SECTOR], data[FLASHDISK_SECTORS][FLASHDISK_SECTOR];
	const char *command = getenv("FM1_DISK_COMMAND"), *image = getenv("IMAGE");
	uint32_t i;
	FILE *f;
	polls++;
	if(!command || !image)
	{
		/* PUSH is let go, and pressed again; the other things have no effect */
		if(polls == 100 || polls == 220)
			lxr_button(FM1_KEY_0 + 25, 0);
		if(polls == 150)
			lxr_button(FM1_PLAY, 1);
		if(polls == 160)
			lxr_encoder(FM1_ENC_KNOB_1, 5);
		if(polls == 200)
			lxr_button(FM1_KEY_0 + 25, 1);
		return APP_DISK_WAITING;
	}
	if(polls != 2)
		return polls < 2 ? APP_DISK_WAITING : APP_DISK_EJECTED;
	for(i=0;i<disk.blocks;i++)
		memcpy(old[i], disk.read(i), FLASHDISK_SECTOR);
	f = fopen(image, "wb");
	fwrite(old, 1, sizeof(old), f);
	fclose(f);
	printf("disk: the command returns %d\n", system(command));
	f = fopen(image, "rb");
	i = (uint32_t)fread(data, 1, sizeof(data), f);
	fclose(f);
	for(i=0;i<disk.blocks;i++)
		if(memcmp(old[i], data[i], FLASHDISK_SECTOR) && disk.write(i, data[i]) != 0)
			printf("disk: sector %u can't be written\n", i);
	return APP_DISK_CONNECTED;
}
#endif

/* F0 7D 4F 58 number ... F7 -> F0 7D 4F 59 number ... F7 */
int app_sysex(const uint8_t *p, uint32_t n)
{
	uint8_t answer[5 + FILES_PACKED + 1] = { 0xF0, 0x7D, 0x4F, 0x59 };
	uint32_t length;
	if(n < 4 || p[0] != 0x7D || p[1] != 0x4F || p[2] != 0x58)
		return 0;
	answer[4] = p[3];
	length = lxr_files(p + 4, n - 4, answer + 5);
	if(length)
	{
		answer[5 + length] = 0xF7;
		plat_sysex_send(answer, length + 6);
	}
	return 1;
}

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
	plat_usb_audio_route(1);
	/* it calculates voices. Without it the first core does everything */
	plat_cpu2_set(1);
	isStarted = 1;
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

static uint32_t splash_until, draws;

/* events may be handled in between, and that may take long and draw itself (app_pump): then the rest is not needed */
static int draw(void)
{
	const uint32_t number = ++draws;
	int32_t y;
	for(y=0;y<FM1_SCREEN;y+=STRIP)
	{
		strip_y = y;
		cv_begin(FM1_SCREEN, STRIP, C_BLACK);
		if(splash_until)
			fm1_screenSplash(FM1_VERSION);
		else if(strip_y == 0 && say.until)
		{
			const int32_t x = cv_text(6, 6, &FONT_B, say.text[0], C_WHITE);
			cv_text(x + 8, 6, &FONT_B, say.text[1], C_WHITE);
		}
		else
			fm1_screenDraw();
		cv_blit(0, strip_y);
		if(!splash_until)
		{
			app_input_only();
			lxr_events();
		}
		if(number != draws)
			return 0;
	}
	return 1;
}

static void draw_new(void)
{
	if(lxr_screenIsNew() && draw())
		lxr_screenDone();
}

static void show_lights(uint64_t lights, uint32_t level);
static void update_lights(void)
{
	static uint64_t shown;
	static uint32_t shownLight;
	const uint64_t lights = lxr_lights();
	const uint32_t light = lxr_brightness();
	if(flash.isDark && plat_ms() - flash.at < 150u)
		return;
	if(lights == shown && light == shownLight && !flash.isDark)
		return;
	flash.isDark = 0;
	shown = lights;
	shownLight = light;
	show_lights(lights, light >> 8);
}

void app_pump(void)
{
	static uint32_t fed;
#ifdef PLAT_HOST
	/* the simulator has no interrupts: one block of sound for each call */
	static int32_t lr[2 * APP_BLOCK];
	if(load_isOn)
		app_render(lr, APP_BLOCK, 4096);
	(void)fed;
#else
	/* saving a project takes seconds */
	if(plat_ms() - fed > 500u)
	{
		fed = plat_ms();
		fm1_wdt_feed();
	}
#endif
	if(!splash_until)
	{
		update_lights();
		draw_new();
	}
}

void app_splash(void)
{
	splash_until = 1;
	draw();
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
#ifdef PLAT_HOST
	/* on the device plat_enc() switches the interrupts on, whatever they were: never before the start is complete (the start
	 * screen in 0.18 and 0.19 did, and the sound began without the LXR) */
	if(!isStarted)
	{
		fprintf(stderr, "FAIL: the panel is read before app_init() is done\n");
		abort();
	}
#endif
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

/* level 16: fully lit, the others glow. 15: an eighth of it. 14 to 1: a short pulse, 4 to 1.2 % */
static void show_lights(uint64_t lights, uint32_t level)
{
	/* (shorter ones left some keys dark on a device: their LEDs need more than others) */
	static const uint16_t pulse[14] = { 1200, 1320, 1440, 1580, 1740, 1910, 2090, 2300, 2520, 2760, 3030, 3320, 3650, 4000 };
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
	splash_until = plat_ms() + 1500u;
	draw();
}

void app_frame(void)
{
	static uint32_t shown_at;
	const uint32_t now = plat_ms();
	const uint64_t lights = lxr_lights();
	static uint32_t changedLight, light_at;
	const uint32_t light = lxr_brightness();
	app_input_only();
	if(light != changedLight)
	{
		light_at = now;
		changedLight = light;
	}
	update_lights();
	/* saving interrupts the sound for a moment: not while the sequencer runs */
	if(light != savedLight && now - light_at > 2000u && !(lights >> FM1_PLAY & 1u))
	{
		const uint8_t bytes[2] = { (uint8_t)light, (uint8_t)(light >> 8) };
		savedLight = light;
		plat_store_save(OBJ_LIGHT, bytes, sizeof(bytes));
	}
	if(now - shown_at >= 1000u)
	{
		const uint32_t f = plat_lock();
		lxr_setLoad(load_gaps);
		plat_unlock(f);
		shown_at = now;
	}
	if(splash_until)
	{
		if((int32_t)(now - splash_until) < 0 && !plat_buttons() && !plat_keys())
			return;
		splash_until = 0;
		if(draw())
			lxr_screenDone();
	}
	lxr_events();
	if(say.until && now >= say.until)
	{
		say.until = 0;
		if(draw())
			lxr_screenDone();
	}
	draw_new();
	lxr_save();
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
	if(!strcmp(what, "gaps"))
		*got = (int)load_gaps;
	else if(!strcmp(what, "disk_used"))
		*got = (int)flashdisk_used();
	else if(!strcmp(what, "disk_erased"))
		*got = (int)flashdisk_numErased();
	else if(!strcmp(what, "light"))
		*got = (int)(lxr_lights() >> FM1_PLAY & 1u);
	else
		return 0;
	return 1;
}
#endif
