/*
 * The LXR-02 on the panel and the display of the FM-1. Nothing here depends on the platform: the browser version
 * uses it today, the device's firmware will use the same files.
 *
 * Copyright (C) 2026 OLXR2+boris contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */
#ifndef FM1_H
#define FM1_H
#include <stdint.h>

/** The panel by its printed labels, in the order of fm1-base's plat.h */
enum Fm1Button
{
	FM1_FX, FM1_SEL, FM1_ENV, FM1_LFO, FM1_EDIT, FM1_GLO, FM1_HOME, FM1_SAVE, FM1_ARP, FM1_SEQ, FM1_PLAY, FM1_REC,
	FM1_OCT_DOWN, FM1_OCT_UP,
	FM1_KEY_0,					//the 27 keys follow, F3 to G5
	FM1_NUM_BUTTONS = FM1_KEY_0 + 27,
	//not on the FM-1, for a picture of the LXR's panel: there CLICK has its own button
	FM1_LXR_OSC = FM1_NUM_BUTTONS, FM1_LXR_CLICK,
	FM1_ALL_BUTTONS
};
enum Fm1Encoder { FM1_ENC_SELECT, FM1_ENC_ALGORITHM, FM1_ENC_PRESETS, FM1_ENC_KNOB_1, FM1_NUM_ENCODERS = FM1_ENC_KNOB_1 + 4,
	//not on the panel, for a computer's arrow keys: the same as PRESETS
	FM1_ENC_SELECTED = FM1_NUM_ENCODERS
};

/* fm1_panel.c */
void fm1_button(uint8_t button, uint8_t isPressed);
void fm1_encoder(uint8_t encoder, int8_t steps);
/** lights of button or key 0..FM1_ALL_BUTTONS-1 */
uint8_t fm1_isLit(uint8_t button);
/** state of the encoder push for the LXR's menu_parseEncoder() */
uint8_t fm1_isPushed(void);

/* fm1_screen.c */
#define FM1_SCREEN 240
/** draws the display if something on it has changed; returns 1 if it did */
uint8_t fm1_screenUpdate(void);
/** the same in two steps: takes over the LXR's text, returns 1 if it is new; draws the text taken last */
uint8_t fm1_screenTake(void);
void fm1_screenDraw(void);
/** brightness of the text, 1..16. The display's light stays full */
extern uint8_t fm1_brightness;
/** the picture at the start: name and version */
void fm1_screenSplash(const char* version);
/** given by the platform: a filled rectangle, colour as RGB565 */
void fm1_fill(int x, int y, int w, int h, uint16_t colour);

/* fm1_lcd.c: the LXR's character display, as the firmware sees it */
extern char fm1_lcd[2][16];
/** 0x80 = visible, 0x10 = second row, low four bits = column */
extern uint8_t fm1_lcdCursor;

/* fm1_menu.c: what the panel and the display need to know about the LXR's menu */
enum Fm1Layout { FM1_LAYOUT_WAIT, FM1_LAYOUT_COLUMNS, FM1_LAYOUT_EDIT, FM1_LAYOUT_TEXT, FM1_LAYOUT_LOAD };
/** how the current text of the display is laid out. WAIT: it is just being changed */
uint8_t fm1_menuLayout(void);
/** the thin line on top, 20 characters */
void fm1_menuHeader(char* line);
/** on the device: the load of both cores in percent, shown instead of the tempo. The first one is 0: the tempo */
extern uint8_t fm1_shownCores[2];
/** the LXR's button for OSC: SELECT1, or SELECT5 for its last screen, CLICK */
uint8_t fm1_menuOscButton(void);
/** 0..3: the knob of the selected setting. NO_KNOB: a list, or a setting opened with PUSH; there the encoder changes it */
#define FM1_NO_KNOB 0xFF
uint8_t fm1_menuSelectedKnob(void);
/** the LXR's encoder, but from the last setting of the last screen on to the first one and back */
void fm1_menuEncoder(int8_t steps, uint8_t isPushed);
/** the page of SHIFT + PROJECT: 0 none, 1 cores and voices, 2 engines, 3 effects (only with CPU_METER) */
uint8_t fm1_menuLoadPage(void);
/** 1 if a voice button now selects a voice (and doesn't mute or copy) */
uint8_t fm1_menuVoicesSelect(void);

/* fm1_load.c: how long what takes, in ticks of 24 MHz per block of 64 frames */
#define FM1_BLOCK_TICKS 34830u
enum Fm1Load
{
	FM1_LOAD_VOICE_1,			//to voice 6
	FM1_LOAD_CORE_1 = 6, FM1_LOAD_CORE_2, FM1_LOAD_EFFECTS,
	FM1_LOAD_COMP, FM1_LOAD_TAPE, FM1_LOAD_EQ, FM1_LOAD_REVERB, FM1_LOAD_DJ,
	FM1_LOAD_FX_1,				//by fxBus.fxType, from FX_DISTORTION on
	FM1_LOAD_NUM = FM1_LOAD_FX_1 + 5
};
#define FM1_LOAD_ROWS 11
void fm1_loadAdd(uint8_t what, uint32_t ticks);
void fm1_loadReset(void);
/** once a second: writes the page's rows, of 19 characters */
void fm1_loadShow(uint8_t page);
extern char fm1_loadText[FM1_LOAD_ROWS][20];
/** given by the platform: how many blocks were late since the start */
extern uint32_t fm1_loadGaps;
#endif
