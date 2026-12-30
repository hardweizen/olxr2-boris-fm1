/*
 * Takes the place of the LXR's lcd.c: keeps the characters that the firmware writes, fm1_screen.c draws them.
 *
 * Copyright (C) 2026 OLXR2+boris contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "fm1.h"
#include "lcd.h"
#include <string.h>

char fm1_lcd[2][16];
uint8_t fm1_lcdCursor;
uint8_t lcd_process_display_interrupt = 0;
static uint8_t lcd_row, lcd_column;

void lcd_init(void)	{ lcd_clear(); }
void lcd_showSplash()	{}
void lcd_clear(void)
{
	memset(fm1_lcd, ' ', sizeof(fm1_lcd));
	lcd_row = lcd_column = 0;
}
void lcd_home(void)	{ lcd_row = lcd_column = 0; }
void lcd_setcursor(uint8_t x, uint8_t y)
{
	lcd_column = x;
	lcd_row = y == 2;
}
void lcd_data(uint8_t data)
{
	if(lcd_column < 16)
		fm1_lcd[lcd_row][lcd_column] = data ? (char)data : ' ';
	lcd_column++;
}
void lcd_string(const char* data)
{
	while(*data)
		lcd_data((uint8_t)*data++);
}
void lcd_command(uint8_t data)	{ (void)data; }
void lcd_generatechar(uint8_t code, const uint8_t* data)	{ (void)code; (void)data; }
void lcd_turnOn(uint8_t isOn, uint8_t cursorOn)
{
	(void)isOn;
	fm1_lcdCursor = (uint8_t)((cursorOn ? 0x80 : 0) | lcd_row << 4 | (lcd_column & 15));
}
//the non-blocking versions are always ready
uint8_t lcd_clear_nonblock(void)	{ lcd_clear(); return 1; }
uint8_t lcd_data_nonBlock(uint8_t data)	{ lcd_data(data); return 1; }
uint8_t lcd_setcursor_nonBlock(uint8_t x, uint8_t y)	{ lcd_setcursor(x, y); return 1; }
uint8_t lcd_generatechar_nonBlock(uint8_t code, const uint8_t* data)	{ (void)code; (void)data; return 1; }
uint8_t lcd_turnOn_nonblock(uint8_t isOn, uint8_t cursorOn)
{
	lcd_turnOn(isOn, cursorOn);
	return 1;
}
