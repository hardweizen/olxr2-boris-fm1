/*
 * What the FM-1's panel and display need to know about the LXR's menu. Its state is private to the LXR's menu.c, so
 * this file includes that one, unchanged, instead of compiling it on its own.
 *
 * Copyright (C) 2026 OLXR2+boris contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */
#define FM1_INCLUDES_MENU		//(device/prepare.py: menu.c is empty without it)
#include "../lxr/Core/Src/menu/menu.c"
#include "fm1.h"
#include <ctype.h>

#define OSC_SUB_PAGE 0
#define CLICK_SUB_PAGE 4

static uint8_t fm1_subPage(void)	{ return (menuIndex & MASK_PAGE) >> PAGE_SHIFT; }
static uint8_t fm1_isSecondScreen(void)	{ return (menuIndex & MASK_PARAMETER) > 3; }
static uint8_t fm1_isVoicePage(void)	{ return menu_activePage <= VOICE7_PAGE; }

static uint8_t fm1_pageLayout(void)
{
	if(menu_activePage == LOAD_PAGE || menu_activePage == SAVE_PAGE || menu_activePage == VOICE_LOAD_PAGE
			|| (menu_activePage >= PATTERN_LOAD_PAGE && menu_activePage <= SONG_MODE_PAGE)
			|| copyClear_showClearMenu == 1 || engineMenu_shown || buttonHandler_shownPerfEffect())
		return FM1_LAYOUT_TEXT;
	if(menu_activePage == MENU_MIDI_PAGE && (fm1_subPage() == LOAD_WAVES_SUB_PAGE || fm1_subPage() == CARD_SUB_PAGE))
		return FM1_LAYOUT_TEXT;
	if(editModeActive)
		return streamBrowser_isFor(menu_activeParameterNumber()) ? FM1_LAYOUT_TEXT : FM1_LAYOUT_EDIT;
	return FM1_LAYOUT_COLUMNS;
}

uint8_t fm1_menuSelectedKnob(void)
{
	return fm1_pageLayout() == FM1_LAYOUT_COLUMNS || buttonHandler_shownPerfEffect() ? menuIndex & 3 : FM1_NO_KNOB;
}

uint8_t fm1_menuLoadPage(void)
{
#if CPU_METER
	return menu_cpuMeterPage();
#else
	return 0;
#endif
}

uint8_t fm1_menuLayout(void)
{
	if(display_needs_clear_all || display_needs_refresh || display_refresh_state != 0)
		return FM1_LAYOUT_WAIT;
	if(fm1_menuLoadPage())
		return FM1_LAYOUT_LOAD;
	//something wrote past the menu ("Loading Project")
	if(!lcd_process_display_interrupt || memcmp(fm1_lcd[0], editDisplayBuffer[0], 16) || memcmp(fm1_lcd[1], editDisplayBuffer[1], 16))
		return FM1_LAYOUT_TEXT;
	return fm1_pageLayout();
}

uint8_t fm1_menuVoicesSelect(void)
{
	return menu_activePage != PERF_PAGE && !buttonHandler_getShift() && copyClear_Mode == MODE_NONE;
}

uint8_t fm1_menuOscButton(void)
{
	if(!fm1_isVoicePage() || buttonHandler_getMode() != SELECT_MODE_VOICE || buttonHandler_getShift())
		return BUT_SELECT1;
	const uint8_t sub = fm1_subPage();
	const uint8_t isLast = fm1_isSecondScreen() || !has2ndPage(sub);
	if(sub == CLICK_SUB_PAGE && !isLast)
		return BUT_SELECT5;
	if((sub == OSC_SUB_PAGE && isLast && menu_isScreen(CLICK_SUB_PAGE)) || sub == CLICK_SUB_PAGE)
	{
		//the other page opens with its first screen
		menuIndex = (uint8_t)(menuIndex & ~MASK_PARAMETER);
		return sub == CLICK_SUB_PAGE ? BUT_SELECT1 : BUT_SELECT5;
	}
	return BUT_SELECT1;
}

//the next setting behind (inc 1) or before (inc -1) this place; 8: none
static uint8_t fm1_nextSetting(const uint8_t sub, int8_t parameter, const int8_t inc)
{
	const uint8_t* const texts = &menu_getPage(menu_activePage, sub)->top1;
	for(parameter = (int8_t)(parameter + inc);parameter >= 0 && parameter < 8;parameter = (int8_t)(parameter + inc))
		if(texts[parameter] != TEXT_EMPTY && texts[parameter] != TEXT_SKIP)
			return (uint8_t)parameter;
	return 8;
}

void fm1_menuEncoder(int8_t steps, const uint8_t isPushed)
{
	const uint8_t isQuestion = menu_activePage == MENU_MIDI_PAGE && !editModeActive && !engineMenu_shown && !copyClear_showClearMenu;
	if(fm1_menuSelectedKnob() == FM1_NO_KNOB && !isQuestion)
	{
		menu_parseEncoder(steps, isPushed);
		return;
	}
	const int8_t inc = steps > 0 ? 1 : -1;
	const uint8_t sub = fm1_subPage();
	//CLICK is a part of OSC here, the LXR goes round in each of them
	if(fm1_isVoicePage() && !isQuestion && (sub == OSC_SUB_PAGE || sub == CLICK_SUB_PAGE)
			&& fm1_nextSetting(sub, menuIndex & MASK_PARAMETER, inc) == 8 && menu_isScreen(CLICK_SUB_PAGE))
	{
		const uint8_t other = sub == OSC_SUB_PAGE ? CLICK_SUB_PAGE : OSC_SUB_PAGE;
		const uint8_t goesRound = inc > 0 ? sub == CLICK_SUB_PAGE : sub == OSC_SUB_PAGE;
		const uint8_t parameter = fm1_nextSetting(other, inc > 0 ? -1 : 8, inc);
		if(goesRound && !activeParameters[PAR_MENU_WRAP])
			return;
		if(parameter != 8)
		{
			menuIndex = (uint8_t)(other << PAGE_SHIFT | parameter);
			led_setActiveSelectButton(menu_getSubPage());
			menu_repaintAll();
			return;
		}
	}
	menu_parseEncoder(inc, isPushed);
}

static uint8_t fm1_screensOf(const uint8_t sub)
{
	return menu_isScreen(sub) ? (uint8_t)(1 + has2ndPage(sub)) : 0;
}

//the number of the shown screen and how many its button goes through
static void fm1_countScreens(uint8_t* shown, uint8_t* all)
{
	const uint8_t sub = fm1_subPage();
	uint8_t first = sub, last = sub;
	if(fm1_isVoicePage())
	{
		if(sub == OSC_SUB_PAGE || sub == CLICK_SUB_PAGE)
		{
			const uint8_t osc = fm1_screensOf(OSC_SUB_PAGE);
			*all = (uint8_t)(osc + fm1_screensOf(CLICK_SUB_PAGE));
			*shown = (uint8_t)((sub == CLICK_SUB_PAGE ? osc : 0) + fm1_isSecondScreen() + 1);
			return;
		}
		if(sub == MIX_SUB_PAGE || sub == MIX_SUB_PAGE_2)
		{
			first = MIX_SUB_PAGE;
			last = MIX_SUB_PAGE_2;
		}
	}
	else if(menu_hasScreenRow())
	{
		first = 0;
		while(menu_isScreen((uint8_t)(last + 1)))
			last++;
	}
	*shown = (uint8_t)(fm1_isSecondScreen() + 1);
	*all = 0;
	for(uint8_t i=first;i<=last;i++)
	{
		if(i < sub)
			*shown = (uint8_t)(*shown + fm1_screensOf(i));
		*all = (uint8_t)(*all + fm1_screensOf(i));
	}
}

uint8_t fm1_shownCores[2];
void fm1_menuHeader(char* line)
{
	static const char* const subPages[] = { "OSC", "AEG", "MOD", "FM", "CLICK", "FILTER", "LFO", "MIX", "MIX" };
	const uint8_t sub = fm1_subPage();
	const uint8_t voice = menu_getActiveVoice();
	const uint8_t slot = voice < NUM_VOICE_SLOTS ? voice : NUM_VOICE_SLOTS - 1;
	const char* const engine = kitEngines_info[kitEngines[slot]].name;
	const uint8_t loadPage = fm1_menuLoadPage();
	//both cores need more place than the tempo
	const uint8_t room = fm1_shownCores[0] ? 14 : 16;
	const uint8_t isMenu = fm1_menuLayout() == FM1_LAYOUT_TEXT;
	char text[40], screens[8] = "";

	uint8_t shown = 1, all = 1;
	if(!isMenu && menu_activePage < NUM_PAGES)
		fm1_countScreens(&shown, &all);
	if(all > 1)
		snprintf(screens, sizeof(screens), " %u/%u", shown % 10, all % 10);

	if(loadPage)
		snprintf(text, sizeof(text), "%s %u/3", loadPage == 1 ? "LOAD" : loadPage == 2 ? "ENGINES" : "EFFECTS", loadPage);
	else if(isMenu)
		snprintf(text, sizeof(text), "%u %s", voice + 1, engine);
	else if(fm1_isVoicePage())
	{
		snprintf(text, sizeof(text), "%u %s %s%s", voice + 1, engine, subPages[sub], screens);
		if(strlen(text) > room)
			snprintf(text, sizeof(text), "%u %s %s%s", voice + 1, kitEngines_info[kitEngines[slot]].shortName, subPages[sub], screens);
		if(strlen(text) > room)
			snprintf(text, sizeof(text), "%u %s%s", voice + 1, subPages[sub], screens);
	}
	else
	{
		const char* name = "";
		switch(menu_activePage)
		{
		case MENU_MIDI_PAGE:	name = "CONFIG"; break;
		case PERF_PAGE:			name = "PERF"; break;
		case RECORDING_PAGE:	name = "RECORD"; break;
		case PATTERN_SETTINGS_PAGE:	name = "PATTERN"; break;
		case FX_MODE_PAGE:
			name = sub == FX_REVERB_SUB_PAGE ? "REVERB" : sub == FX_COMP_SUB_PAGE ? "COMPRESSOR" : sub == FX_TAPE_SUB_PAGE ? "TAPE" : sub == FX_EQ_SUB_PAGE ? "EQ" : "EFFECT";
			break;
		case SEQ_PAGE:
		case EUKLID_PAGE:
			snprintf(text, sizeof(text), "%s %u", menu_activePage == SEQ_PAGE ? (room < 16 ? "STEP" : "STEP TRACK") : "TRACK", voice + 1);
			name = text;
			break;
		default: break;
		}
		char whole[40];
		snprintf(whole, sizeof(whole), "%s%s", name, screens);
		strcpy(text, whole);
	}

	char tempo[8];
	const uint8_t bpm = activeParameters[PAR_BPM];
	if(fm1_shownCores[0])
		snprintf(tempo, sizeof(tempo), "%2u %2u", fm1_shownCores[0] % 100, fm1_shownCores[1] % 100);
	else if(bpm < 2)
		strcpy(tempo, bpm ? "MID" : "EXT");
	else
		snprintf(tempo, sizeof(tempo), "%3u", bpm);
	memset(line, ' ', 20);
	for(uint8_t i=0;text[i] && i<room;i++)
		line[i] = (char)toupper((unsigned char)text[i]);
	memcpy(&line[20 - strlen(tempo)], tempo, strlen(tempo));
	line[20] = 0;
}
