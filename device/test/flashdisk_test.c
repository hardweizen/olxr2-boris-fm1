/* flashdisk.c on a PC: random writes against a copy in memory, switching off at any moment, full disk.
 * cc -O2 -g -fsanitize=address,undefined -Idevice device/flashdisk.c device/test/flashdisk_test.c -o /tmp/fd && /tmp/fd
 * SPDX-License-Identifier: GPL-3.0-only */
#include "flashdisk.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SIZE (FLASHDISK_BLOCKS * 4096)
static _Alignas(4) uint8_t flash[SIZE];
static uint8_t model[FLASHDISK_SECTORS][512], next[512];
static uint8_t forgotten[FLASHDISK_SECTORS];
static int erases[FLASHDISK_BLOCKS];
static long budget = -1;		/* bytes until the power goes off */
static jmp_buf off;
const uint8_t* flashdisk_flash(uint32_t offset)	{ return &flash[offset]; }
static void power(void)	{ if(budget >= 0 && budget-- == 0) longjmp(off, 1); }
int flashdisk_flashErase(uint32_t offset)
{
	erases[offset / 4096]++;
	for(int i=0;i<4096;i++) { flash[offset + i] = 0xFF; if(i % 64 == 0) power(); }
	return 1;
}
int flashdisk_flashWrite(uint32_t offset, const void* data, uint32_t size)
{
	for(uint32_t i=0;i<size;i++) { power(); if((flash[offset + i] & ((uint8_t*)data)[i]) != ((uint8_t*)data)[i]) { printf("written twice\n"); exit(1); } flash[offset + i] &= ((uint8_t*)data)[i]; }
	return 1;
}
static void make(uint8_t* data)
{
	const int kind = rand() % 4;
	for(int i=0;i<512;i++)
		data[i] = kind == 0 ? 0 : kind == 1 ? (uint8_t)rand() : kind == 2 ? (uint8_t)(i % 7 * 30 + (rand() % 40 == 0)) : (uint8_t)(rand() % 3);
}
static void check(int except)
{
	uint8_t data[512];
	for(int s=0;s<FLASHDISK_SECTORS;s++)
		if(forgotten[s]) continue;
		else if(!flashdisk_read((uint32_t)s, data) || (memcmp(data, model[s], 512) && !(s == except && !memcmp(data, next, 512)))) { printf("sector %d is wrong\n", s); exit(1); }
		else if(s == except) memcpy(model[s], data, 512);
}
int main(void)
{
	for(int i=0;i<SIZE;i++) flash[i] = (uint8_t)rand();		/* what another firmware left */
	flashdisk_open();
	check(-1);
	static volatile int sector, offs, fulls;
	for(volatile int round=0;round<400;round++)
	{
		budget = rand() % 3 ? rand() % 60000 : -1;
		if(!setjmp(off))
			for(int i=0;i<400;i++)
			{
				sector = rand() % (round % 50 < 25 ? 300 : 700);
				make(next);
				if(forgotten[sector]) { forgotten[sector] = 0; memset(next, 0, 512); if(!flashdisk_write((uint32_t)sector, next)) forgotten[sector] = 1; else memset(model[sector], 0, 512); continue; }
				if(rand() % 8 == 0) { forgotten[sector] = 1; flashdisk_forget((uint32_t)sector); continue; }
				if(flashdisk_write((uint32_t)sector, next)) memcpy(model[sector], next, 512);
				else fulls++;
				if(rand() % 50 == 0) flashdisk_tidy();
				sector = -1;
			}
		else
		{
			offs++;
			if(sector >= 0 && !memcmp(next, (uint8_t[512]){0}, 512)) forgotten[sector] = 1;	/* maybe it was one */
		}
		budget = -1;
		if(rand() % 2 || sector >= 0) flashdisk_open();
		check(sector);
	}
	memset(forgotten, 0, sizeof(forgotten));
	for(int s=0;s<FLASHDISK_SECTORS;s++) flashdisk_read((uint32_t)s, model[s]);
	/* fill it, then free it again */
	for(int s=0;s<FLASHDISK_SECTORS;s++) { make(next); if(flashdisk_write((uint32_t)s, next)) memcpy(model[s], next, 512); }
	check(-1);
	printf("full at %u %%\n", (unsigned)flashdisk_used());
	for(int s=100;s<FLASHDISK_SECTORS;s++) { flashdisk_forget((uint32_t)s); memset(model[s], 0, 512); }
	for(int i=0;i<20000;i++) { const int s = rand() % 100; make(next); if(!flashdisk_write((uint32_t)s, next)) { printf("not free\n"); return 1; } memcpy(model[s], next, 512); }
	check(-1);
	int least = 1 << 30, most = 0;
	for(int b=0;b<FLASHDISK_BLOCKS;b++) { if(erases[b] < least) least = erases[b]; if(erases[b] > most) most = erases[b]; }
	printf("ok: switched off %d times, full %d times, erases %d to %d\n", offs, fulls, least, most);
	return 0;
}
