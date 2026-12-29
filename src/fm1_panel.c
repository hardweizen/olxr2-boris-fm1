/*
 * The LXR's buttons, lights and encoder on the FM-1's panel. The layout is this one table.
 *
 * Copyright (C) 2026 OLXR2+boris contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "fm1.h"
#include "buttonHandler.h"
#include "ledHandler.h"
#include "menu/menu.h"
#include "main.h"

#define ENCODER_PUSH 0xFE		//not a button of the LXR's matrix

//buttons and lights of the LXR have the same numbers
static const uint8_t fm1_panel[FM1_ALL_BUTTONS] =
{
	[FM1_FX] = BUT_SELECT1,		//OSC, its last screen is CLICK (SELECT5)
	[FM1_SEL] = BUT_SELECT2,	//AEG
	[FM1_ENV] = BUT_SELECT3,	//MOD
	[FM1_LFO] = BUT_SELECT4,	//FM
	[FM1_EDIT] = BUT_SELECT6,	//FILTER
	[FM1_GLO] = BUT_MODE4,		//SAVE
	[FM1_HOME] = BUT_MODE1,		//VOICE
	[FM1_SAVE] = BUT_MODE2,		//PERF
	[FM1_ARP] = BUT_SELECT7,	//LFO
	[FM1_SEQ] = BUT_SELECT8,	//MIX
	[FM1_PLAY] = BUT_START_STOP,
	[FM1_REC] = BUT_REC,
	[FM1_OCT_DOWN] = BUT_SHIFT,
	[FM1_OCT_UP] = BUT_COPY,
	//white keys: the steps
	[FM1_KEY_0 + 0] = BUT_SEQ1, [FM1_KEY_0 + 2] = BUT_SEQ2, [FM1_KEY_0 + 4] = BUT_SEQ3, [FM1_KEY_0 + 6] = BUT_SEQ4,
	[FM1_KEY_0 + 7] = BUT_SEQ5, [FM1_KEY_0 + 9] = BUT_SEQ6, [FM1_KEY_0 + 11] = BUT_SEQ7, [FM1_KEY_0 + 12] = BUT_SEQ8,
	[FM1_KEY_0 + 14] = BUT_SEQ9, [FM1_KEY_0 + 16] = BUT_SEQ10, [FM1_KEY_0 + 18] = BUT_SEQ11, [FM1_KEY_0 + 19] = BUT_SEQ12,
	[FM1_KEY_0 + 21] = BUT_SEQ13, [FM1_KEY_0 + 23] = BUT_SEQ14, [FM1_KEY_0 + 24] = BUT_SEQ15, [FM1_KEY_0 + 26] = BUT_SEQ16,
	//black keys: voices, LOAD, bars, encoder push
	[FM1_KEY_0 + 1] = BUT_VOICE_1, [FM1_KEY_0 + 3] = BUT_VOICE_2, [FM1_KEY_0 + 5] = BUT_VOICE_3, [FM1_KEY_0 + 8] = BUT_VOICE_4,
	[FM1_KEY_0 + 10] = BUT_VOICE_5, [FM1_KEY_0 + 13] = BUT_VOICE_6, [FM1_KEY_0 + 15] = BUT_VOICE_7,
	[FM1_KEY_0 + 17] = BUT_MODE3,	//LOAD
	[FM1_KEY_0 + 20] = BUT_PAGE_DOWN, [FM1_KEY_0 + 22] = BUT_PAGE_UP,
	[FM1_KEY_0 + 25] = ENCODER_PUSH,
	[FM1_LXR_OSC] = BUT_SELECT1, [FM1_LXR_CLICK] = BUT_SELECT5,
};

//the LXR's shift registers
uint8_t din_inputData[5];
uint8_t dout_outputData[5];
static uint8_t fm1_pushed;

static void fm1_lxrButton(const uint8_t button, const uint8_t isPressed)
{
	//the firmware also reads the inputs (SHIFT, COPY, LOAD, SAVE); like dio_process(): after the call when released
	const uint8_t inMatrix = button < BUT_PAGE_DOWN;
	if(isPressed)
	{
		if(inMatrix)
			din_inputData[button / 8] |= (uint8_t)(1 << (button & 7));
		buttonHandler_buttonPressed(button);
	}
	else
	{
		if(inMatrix)
			din_inputData[button / 8] &= (uint8_t)~(1 << (button & 7));
		buttonHandler_buttonReleased(button);
	}
}

void fm1_button(uint8_t button, uint8_t isPressed)
{
	static uint8_t oscButton = BUT_SELECT1;
	if(button >= FM1_ALL_BUTTONS)
		return;
	uint8_t lxr = fm1_panel[button];
	if(lxr == ENCODER_PUSH)
	{
		//at once: a short press must not get lost between two polls
		fm1_pushed = isPressed;
		menu_parseEncoder(0, isPressed);
		return;
	}
	if(button == FM1_FX)
	{
		if(isPressed)
			oscButton = fm1_menuOscButton();
		lxr = oscButton;
	}
	fm1_lxrButton(lxr, isPressed);
}

uint8_t fm1_isPushed(void)	{ return fm1_pushed; }

void fm1_encoder(uint8_t encoder, int8_t steps)
{
	if(steps == 0)
		return;
	if(encoder == FM1_ENC_SELECTED)
	{
		const uint8_t knob = fm1_menuSelectedKnob();
		encoder = knob == FM1_NO_KNOB ? FM1_ENC_SELECT : (uint8_t)(FM1_ENC_KNOB_1 + knob);
	}
	if(encoder == FM1_ENC_CURSOR)
	{
		if(fm1_menuIsValue())
			steps = (int8_t)-steps;
		encoder = FM1_ENC_SELECT;
	}
	if(encoder >= FM1_ENC_KNOB_1 && encoder < FM1_NUM_ENCODERS)
	{
		menu_parseKnobValue((uint8_t)(encoder - FM1_ENC_KNOB_1), steps);
		menu_repaint();
		return;
	}
	if(encoder == FM1_ENC_ALGORITHM)
	{
		const int voice = menu_getActiveVoice() + (steps > 0 ? 1 : -1);
		if(voice < 0 || voice > 6 || !fm1_menuVoicesSelect())
			return;
		fm1_lxrButton((uint8_t)(BUT_VOICE_1 + voice), 1);
		fm1_lxrButton((uint8_t)(BUT_VOICE_1 + voice), 0);
		return;
	}
	if(encoder == FM1_ENC_PRESETS && !fm1_menuIsKitList())
	{
		//LOAD + KIT; the next turn chooses
		fm1_lxrButton(BUT_MODE3, 1);
		fm1_lxrButton(BUT_SEQ8, 1);
		fm1_lxrButton(BUT_SEQ8, 0);
		fm1_lxrButton(BUT_MODE3, 0);
		return;
	}
	//SELECT, or the kit list by PRESETS: the LXR's encoder
	fm1_menuEncoder(steps, fm1_pushed);
}

static uint8_t fm1_lxrLight(const uint8_t led)
{
	if(led == LED_PAGE_DOWN)
		return (LED_43_GPIO_Port->ODR & LED_43_Pin) != 0;
	return (dout_outputData[led / 8] >> (led & 7)) & 1;
}

uint8_t fm1_isLit(uint8_t button)
{
	if(button >= FM1_ALL_BUTTONS)
		return 0;
	const uint8_t lxr = fm1_panel[button];
	if(lxr == ENCODER_PUSH)
		return fm1_pushed;
	return fm1_lxrLight(lxr) || (button == FM1_FX && fm1_lxrLight(BUT_SELECT5));
}
