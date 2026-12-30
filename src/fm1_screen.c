/*
 * The LXR's display of 2 x 16 characters on the FM-1's 240 x 240 pixels: a thin line on top and four large rows.
 *
 * Copyright (C) 2026 OLXR2+boris contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "fm1.h"
#include "font.h"
#include <stdio.h>
#include <string.h>

#define WHITE	0xFFFF
#define RED		0xF943		//#ff2a1c, the LXR's display: only for the start
#define LINE_TOP	35
#define LINE_HEIGHT	53
#define MAX_SCALE	5
#define ARROW_UP	0xC5
#define ARROW_DOWN	0xC6

uint8_t fm1_brightness = 16;

//a colour with share / 256 of its light
static uint16_t screen_shade(const uint16_t colour, const uint32_t share)
{
	return (uint16_t)(((colour >> 11) * share >> 8) << 11 | ((colour >> 5 & 63) * share >> 8) << 5 | (colour & 31) * share >> 8);
}

static void screen_text(const char* text, const int len, int x, const int y, const int scale, const uint16_t base)
{
	//1 is an eighth of 16: dark, but readable in a dark room. The gaps between the dots of large characters are darker
	const uint32_t light = fm1_brightness >= 16 ? 256 : 32 + (uint32_t)(fm1_brightness ? fm1_brightness - 1 : 0) * 15;
	const uint16_t colour = screen_shade(base, light), gap = screen_shade(base, light * 170 >> 8);
	const int dot = scale > 2 ? scale - 1 : scale;
	for(int i=0;i<len;i++, x += 6 * scale)
	{
		const uint8_t* const glyph = fm1_font[(uint8_t)text[i]];
		for(int column=0;column<5;column++)
			for(int row=0;row<8;row++)
				if(glyph[column] >> row & 1)
				{
					if(dot != scale)
						fm1_fill(x + column * scale, y + row * scale, scale, scale, gap);
					fm1_fill(x + column * scale, y + row * scale, dot, dot, colour);
				}
	}
}

//one of the four rows; a text of more than 8 characters gets smaller
static void screen_line(const char* text, int len, const int line, const int isRight, const int cursor)
{
	if(line > 3)
		return;
	const int scale = len <= 8 ? MAX_SCALE : 40 / len < 2 ? 2 : 40 / len;
	if(len * 6 * scale > FM1_SCREEN)
		len = FM1_SCREEN / (6 * scale);
	const int x = isRight ? FM1_SCREEN + scale - 2 - len * 6 * scale : 3;
	const int y = LINE_TOP + line * LINE_HEIGHT + (MAX_SCALE - scale) * 4;
	screen_text(text, len, x, y, scale, WHITE);
	if(cursor >= 0 && cursor < len)
		fm1_fill(x + cursor * 6 * scale, y + 8 * scale, 5 * scale - 1, 3, screen_shade(WHITE, fm1_brightness >= 16 ? 256 : fm1_brightness * 16));
}

static int screen_trimmed(const char* text, int len)
{
	while(len && text[len - 1] == ' ')
		len--;
	return len;
}

//16 characters of the LXR in two large rows, broken at a space or behind "[ 12]"
static void screen_halves(const char* row, const int line, const int cursor)
{
	int len = screen_trimmed(row, 16);
	if(len == 16 && ((uint8_t)row[15] == ARROW_UP || (uint8_t)row[15] == ARROW_DOWN))
	{
		//more above or below: at the edge
		screen_text(&row[15], 1, FM1_SCREEN - 16, LINE_TOP + line * LINE_HEIGHT + 8, 3, WHITE);
		len = screen_trimmed(row, 15);
	}
	if(len <= 8)
	{
		screen_line(row, cursor >= len ? cursor + 1 : len, line, 0, cursor);
		return;
	}
	int split = 8, best = 100, isInBrackets = 0;
	for(int i=1;i<len;i++)
	{
		isInBrackets = row[i - 1] == '[' || (isInBrackets && row[i - 1] != ']');
		if(isInBrackets || row[i] == ' ' || (row[i - 1] != ' ' && !(i == 5 && row[4] == ']')))
			continue;
		const int left = screen_trimmed(row, i), right = len - i;
		const int longest = left > right ? left : right;
		if(longest < best)
		{
			best = longest;
			split = i;
		}
	}
	if(cursor >= split)
	{
		screen_line(row, screen_trimmed(row, split), line, 0, -1);
		screen_line(&row[split], len - split > cursor - split ? len - split : cursor - split + 1, line + 1, 0, cursor - split);
	}
	else
	{
		screen_line(row, screen_trimmed(row, split), line, 0, cursor);
		screen_line(&row[split], len - split, line + 1, 0, -1);
	}
}

//one setting with its full name: category, name, value, unit
static void screen_edit(const char* name, const char* value)
{
	screen_halves(name, 0, -1);
	int len = screen_trimmed(value, 16), from = 0;
	const char* const unit = memchr(value, '(', (size_t)len);
	if(unit)
	{
		const char* begin = unit + 1;
		int unitLen = (int)(value + len - begin);
		if(unitLen && begin[unitLen - 1] == ')')
			unitLen--;
		while(unitLen && *begin == ' ')
		{
			begin++;
			unitLen--;
		}
		screen_line(begin, unitLen, 3, 1, -1);
		len = screen_trimmed(value, (int)(unit - value));
	}
	while(from < len && value[from] == ' ')
		from++;
	//a target: its category in the first half, its name in the second
	if(from == 0 && len > 8)
	{
		screen_line(value, screen_trimmed(value, 8), 2, 1, -1);
		screen_line(&value[8], len - 8, 3, 1, -1);
		return;
	}
	screen_line(&value[from], len - from, 2, 1, -1);
}

static struct ScreenText { char lcd[2][16], header[21], load[FM1_LOAD_ROWS][20]; uint8_t cursor, layout, brightness; } shown;

uint8_t fm1_screenTake(void)
{
	static struct ScreenText now;
	const uint8_t layout = fm1_menuLayout();
	if(layout == FM1_LAYOUT_WAIT)
		return 0;
	memcpy(now.lcd, fm1_lcd, sizeof(now.lcd));
	fm1_menuHeader(now.header);
	now.cursor = fm1_lcdCursor;
	now.layout = layout;
	now.brightness = fm1_brightness;
	if(layout == FM1_LAYOUT_LOAD)
	{
		memcpy(now.load, fm1_loadText, sizeof(now.load));
		memset(now.lcd, 0, sizeof(now.lcd));
		now.cursor = 0;
	}
	if(memcmp(&now, &shown, sizeof(now)) == 0)
		return 0;
	shown = now;
	return 1;
}

void fm1_screenDraw(void)
{
	fm1_fill(0, 0, FM1_SCREEN, FM1_SCREEN, 0);
	screen_text(shown.header, 20, 1, 5, 2, WHITE);
	if(shown.layout == FM1_LAYOUT_COLUMNS)
	{
		for(int i=0;i<4;i++)
		{
			screen_line(&shown.lcd[0][4*i], 3, i, 0, -1);
			//three characters, "+-24" has four
			const char* value = &shown.lcd[1][4*i];
			int len = screen_trimmed(value, 4);
			while(len && *value == ' ')
			{
				value++;
				len--;
			}
			screen_line(value, len, i, 1, -1);
		}
	}
	else if(shown.layout == FM1_LAYOUT_LOAD)
	{
		for(int i=0;i<FM1_LOAD_ROWS;i++)
			screen_text(shown.load[i], 19, 1, 30 + i * 19, 2, WHITE);
	}
	else if(shown.layout == FM1_LAYOUT_EDIT)
		screen_edit(shown.lcd[0], shown.lcd[1]);
	else
	{
		const int cursor = shown.cursor & 0x80 ? shown.cursor & 0x1F : -1;
		screen_halves(shown.lcd[0], 0, cursor >= 16 ? -1 : cursor);
		screen_halves(shown.lcd[1], 2, cursor >= 16 ? cursor - 16 : -1);
	}
}

void fm1_screenSplash(const char* version)
{
	char text[24];
	const int len = snprintf(text, sizeof(text), "FM-1 version %s", version);
	fm1_fill(0, 0, FM1_SCREEN, FM1_SCREEN, 0);
	screen_text("OLXR2", 5, (FM1_SCREEN - 5 * 42 + 7) / 2, 48, 7, RED);
	screen_text("+boris", 6, (FM1_SCREEN - 6 * 30 + 5) / 2, 118, 5, RED);
	screen_text(text, len, (FM1_SCREEN - len * 12 + 2) / 2, 190, 2, RED);
}

uint8_t fm1_screenUpdate(void)
{
	if(!fm1_screenTake())
		return 0;
	fm1_screenDraw();
	return 1;
}
