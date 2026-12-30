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
	//not on the panel, for a computer's arrow keys: the knob of the selected row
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
/** given by the platform: a filled rectangle, colour as RGB565 */
void fm1_fill(int x, int y, int w, int h, uint16_t colour);

/* fm1_lcd.c: the LXR's character display, as the firmware sees it */
extern char fm1_lcd[2][16];
/** 0x80 = visible, 0x10 = second row, low four bits = column */
extern uint8_t fm1_lcdCursor;

/* fm1_menu.c: what the panel and the display need to know about the LXR's menu */
enum Fm1Layout { FM1_LAYOUT_WAIT, FM1_LAYOUT_COLUMNS, FM1_LAYOUT_EDIT, FM1_LAYOUT_TEXT };
/** how the current text of the display is laid out. WAIT: it is just being changed */
uint8_t fm1_menuLayout(void);
/** the thin line on top, 20 characters */
void fm1_menuHeader(char* line);
/** test versions for the device: the processor load in percent, shown instead of the tempo. 0: the tempo */
extern uint8_t fm1_shownLoad;
/** the LXR's button for OSC: SELECT1, or SELECT5 for its last screen, CLICK */
uint8_t fm1_menuOscButton(void);
uint8_t fm1_menuIsKitList(void);
/** 0..3: the knob of the selected setting. NO_KNOB: a list, or a setting opened with PUSH; there the encoder changes it */
#define FM1_NO_KNOB 0xFF
uint8_t fm1_menuSelectedKnob(void);
/** the LXR's encoder, but from the last setting of the last screen on to the first one and back */
void fm1_menuEncoder(int8_t steps, uint8_t isPushed);
/** 1 if a voice button now selects a voice (and doesn't mute or copy) */
uint8_t fm1_menuVoicesSelect(void);
#endif
