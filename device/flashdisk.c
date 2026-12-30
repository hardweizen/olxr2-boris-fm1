/*
 * A small compressed disk in the FM-1's flash, for the LXR's files.
 *
 * Each written sector becomes a record: header, then its compressed content. Records are only ever added behind the last
 * one, so a sector's old content stays until the new one is complete: switching off at any time loses no more than what was
 * just being written. The blocks are used in turn; when they run out, the block with the least valid content is copied
 * on and erased. That also spreads the erases over all blocks.
 *
 * Copyright (C) 2026 OLXR2+boris contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "flashdisk.h"
#include <string.h>

#define BLOCK		4096u
#define MAGIC		0x3142584Fu		//"OXB1"
#define NONE		0xFFFFu
#define SPARE		3				//blocks that stay free, for copying
#define RAW			0x8000u			//size: not compressed

typedef struct { uint32_t magic, turn, check; } BlockHead;		//check: ~turn
typedef struct { uint16_t sector, size; uint32_t crc; } Record;	//size: of the content behind it, which is filled up to 4 bytes

static uint16_t map[FLASHDISK_SECTORS];			//where a sector's record is, / 4
static uint8_t wasUsed[FLASHDISK_SECTORS / 8];		//there can be a record in the flash, even if it was forgotten
static uint16_t valid[FLASHDISK_BLOCKS];			//bytes of valid records in a block
static uint32_t turns[FLASHDISK_BLOCKS];			//when a block was begun, 0: it is free
static uint8_t isErased[FLASHDISK_BLOCKS];
static uint32_t lastTurn;
static int current;							//the block that is being filled, -1: none
static uint32_t fill;							//how far

static uint32_t crc_add(uint32_t crc, const void* data, uint32_t size)
{
	static const uint32_t table[16] = {
		0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu, 0x76DC4190u, 0x6B6B51F4u, 0x4DB26158u, 0x5005713Cu,
		0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu, 0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu };
	const uint8_t* bytes = data;
	while(size--)
	{
		crc ^= *bytes++;
		crc = (crc >> 4) ^ table[crc & 15u];
		crc = (crc >> 4) ^ table[crc & 15u];
	}
	return crc;
}
static uint32_t record_crc(const Record* record, const uint8_t* content)
{
	return ~crc_add(crc_add(0xFFFFFFFFu, record, 4), content, record->size & ~RAW);
}
static uint32_t record_length(const uint32_t size)	{ return sizeof(Record) + (((size & ~RAW) + 3u) & ~3u); }
static const Record* record_at(const uint32_t offset)	{ return (const Record*)flashdisk_flash(offset); }

//----------------------------------------------------------------------- compression
//0..127: so many + 1 bytes follow. 128..: repeat (this - 128) + 4 bytes from (next byte + 1, + 256 if the bit 0x40 is set) back
static uint32_t pack(const uint8_t* in, uint8_t* out)
{
	uint32_t size = 0, literals = 0, i = 0;
	while(i < FLASHDISK_SECTOR)
	{
		uint32_t best = 0, from = 0;
		const uint32_t most = FLASHDISK_SECTOR - i < 67 ? FLASHDISK_SECTOR - i : 67;
		for(uint32_t back=1;back<=i && back<=512 && best<most;back++)
		{
			if(in[i - back] != in[i] || (best && in[i - back + best] != in[i + best]))
				continue;
			uint32_t length = 1;
			while(length < most && in[i - back + length] == in[i + length])
				length++;
			if(length > best)
			{
				best = length;
				from = back;
			}
		}
		if(best >= 4)
		{
			if(size + 2 >= FLASHDISK_SECTOR)
				return 0;
			out[size++] = (uint8_t)(0x80 | (from > 256 ? 0x40 : 0) | (best - 4));
			out[size++] = (uint8_t)(from - 1);
			i += best;
			literals = 0;
		}
		else
		{
			if(size + 2 >= FLASHDISK_SECTOR)
				return 0;
			if(literals == 0 || literals == 128)
			{
				literals = 0;
				out[size++] = 0;
			}
			out[size++] = in[i++];
			out[size - 2 - literals] = (uint8_t)literals;
			literals++;
		}
	}
	return size;
}
static int unpack(const uint8_t* in, const uint32_t size, uint8_t* out)
{
	uint32_t from = 0, to = 0;
	while(from < size)
	{
		const uint32_t code = in[from++];
		if(code < 0x80)
		{
			if(to + code + 1 > FLASHDISK_SECTOR || from + code + 1 > size)
				return 0;
			memcpy(&out[to], &in[from], code + 1);
			to += code + 1;
			from += code + 1;
			continue;
		}
		const uint32_t length = (code & 0x3F) + 4;
		if(from >= size)
			return 0;
		const uint32_t back = in[from++] + 1u + (code & 0x40 ? 256u : 0u);
		if(back > to || to + length > FLASHDISK_SECTOR)
			return 0;
		for(uint32_t i=0;i<length;i++, to++)
			out[to] = out[to - back];
	}
	return to == FLASHDISK_SECTOR;
}

//----------------------------------------------------------------------- blocks
static void map_set(const uint32_t sector, const uint32_t offset, const uint32_t length)
{
	if(map[sector] != NONE)
	{
		const uint32_t old = map[sector] * 4u;
		valid[old / BLOCK] = (uint16_t)(valid[old / BLOCK] - record_length(record_at(old)->size));
	}
	map[sector] = length ? (uint16_t)(offset / 4u) : NONE;
	wasUsed[sector / 8] |= (uint8_t)(1u << sector % 8);
	if(length)
		valid[offset / BLOCK] = (uint16_t)(valid[offset / BLOCK] + length);
}

//a record at offset: its length. 0: none, or it wasn't written completely
static uint32_t record_check(const uint32_t offset)
{
	const uint32_t left = BLOCK - offset % BLOCK;
	if(left < sizeof(Record))
		return 0;
	const Record* const record = record_at(offset);
	const uint32_t length = record_length(record->size);
	if(record->sector >= FLASHDISK_SECTORS || (record->size & ~RAW) > FLASHDISK_SECTOR || length > left)
		return 0;
	return record_crc(record, (const uint8_t*)(record + 1)) == record->crc ? length : 0;
}
static int is_blank(uint32_t offset, const uint32_t end)
{
	for(;offset<end;offset+=4)
		if(*(const uint32_t*)flashdisk_flash(offset) != 0xFFFFFFFFu)
			return 0;
	return 1;
}

void flashdisk_open(void)
{
	memset(map, 0xFF, sizeof(map));
	memset(wasUsed, 0, sizeof(wasUsed));
	memset(valid, 0, sizeof(valid));
	memset(turns, 0, sizeof(turns));
	memset(isErased, 0, sizeof(isErased));
	lastTurn = 0;
	current = -1;
	for(uint32_t b=0;b<FLASHDISK_BLOCKS;b++)
	{
		const BlockHead* const head = (const BlockHead*)flashdisk_flash(b * BLOCK);
		if(head->magic == MAGIC && head->check == ~head->turn && head->turn)
			turns[b] = head->turn;
		else
			isErased[b] = (uint8_t)is_blank(b * BLOCK, (b + 1) * BLOCK);
	}
	//in the order they were written, so that the newest content of a sector wins
	for(;;)
	{
		int next = -1;
		for(int b=0;b<FLASHDISK_BLOCKS;b++)
			if(turns[b] > lastTurn && (next < 0 || turns[b] < turns[next]))
				next = b;
		if(next < 0)
			break;
		lastTurn = turns[next];
		current = next;
		fill = sizeof(BlockHead);
		for(uint32_t length;fill < BLOCK && (length = record_check((uint32_t)next * BLOCK + fill)) != 0;fill += length)
			map_set(record_at((uint32_t)next * BLOCK + fill)->sector, (uint32_t)next * BLOCK + fill, length);
	}
	//something half written behind the last record: go on in another block
	if(current >= 0 && !is_blank((uint32_t)current * BLOCK + fill, ((uint32_t)current + 1) * BLOCK))
		fill = BLOCK;
}

static int block_free(const uint32_t b)	{ return turns[b] == 0; }
static uint32_t blocks_free(void)
{
	uint32_t num = 0;
	for(uint32_t b=0;b<FLASHDISK_BLOCKS;b++)
		num += (uint32_t)block_free(b);
	return num;
}
static int block_erase(const uint32_t b)
{
	if(!isErased[b])
		isErased[b] = flashdisk_flashErase(b * BLOCK) && is_blank(b * BLOCK, (b + 1) * BLOCK);
	return isErased[b];
}
//begins a free block, one that is erased already if there is one; the search goes on where it ended last time
static int block_begin(void)
{
	static uint32_t last;
	for(int wantErased=1;wantErased>=0;wantErased--)
		for(uint32_t i=1;i<=FLASHDISK_BLOCKS;i++)
		{
			const uint32_t b = (last + i) % FLASHDISK_BLOCKS;
			if(!block_free(b) || (wantErased && !isErased[b]) || !block_erase(b))
				continue;
			const BlockHead head = { MAGIC, lastTurn + 1, ~(lastTurn + 1) };
			isErased[b] = 0;
			if(!flashdisk_flashWrite(b * BLOCK, &head, sizeof(head)))
				continue;
			turns[b] = ++lastTurn;
			last = b;
			current = (int)b;
			fill = sizeof(BlockHead);
			return 1;
		}
	return 0;
}
//adds a record, without looking for space
static int record_add(const Record* record, const uint8_t* content)
{
	static uint8_t whole[sizeof(Record) + FLASHDISK_SECTOR] __attribute__((aligned(4)));
	const uint32_t length = record_length(record->size), size = record->size & ~RAW;
	memset(whole, 0xFF, length);
	memcpy(whole, record, sizeof(Record));
	memcpy(&whole[sizeof(Record)], content, size);
	for(int tries=0;tries<3;tries++)
	{
		if((current < 0 || fill + length > BLOCK) && !block_begin())
			return 0;
		const uint32_t offset = (uint32_t)current * BLOCK + fill;
		//(half of it doesn't exist: its check is wrong)
		if(flashdisk_flashWrite(offset, whole, length) && memcmp(record_at(offset), whole, length) == 0)
		{
			map_set(record->sector, offset, length);
			fill += length;
			return 1;
		}
		fill = BLOCK;		//a bad place
	}
	return 0;
}
//makes a block free: copies on what is valid in the one with the least of it
static int block_empty(uint8_t* content)
{
	int least = -1;
	for(int b=0;b<FLASHDISK_BLOCKS;b++)
		if(b != current && !block_free((uint32_t)b) && (least < 0 || valid[b] < valid[least]))
			least = b;
	if(least < 0 || valid[least] > BLOCK - BLOCK / 16)
		return 0;
	const uint32_t start = (uint32_t)least * BLOCK;
	uint32_t length;
	for(uint32_t at=sizeof(BlockHead);valid[least] && at < BLOCK && (length = record_check(start + at)) != 0;at += length)
	{
		const Record record = *record_at(start + at);
		if(map[record.sector] != (start + at) / 4)
			continue;
		//(from the RAM: the flash can't be read while it is written)
		memcpy(content, record_at(start + at) + 1, record.size & ~RAW);
		if(!record_add(&record, content))
			return 0;
	}
	if(valid[least])
		return 0;
	turns[least] = 0;
	//its old records must not come back before the ones that replaced them: erased or not, their turn is older
	return 1;
}

//----------------------------------------------------------------------- sectors
int flashdisk_read(const uint32_t sector, uint8_t* data)
{
	if(sector >= FLASHDISK_SECTORS)
		return 0;
	if(map[sector] == NONE)
	{
		memset(data, 0, FLASHDISK_SECTOR);
		return 1;
	}
	const Record* const record = record_at(map[sector] * 4u);
	const uint8_t* const content = (const uint8_t*)(record + 1);
	if(record->size & RAW)
		memcpy(data, content, FLASHDISK_SECTOR);
	else
		return unpack(content, record->size, data);
	return 1;
}

uint32_t flashdisk_numErased(void)
{
	uint32_t num = 0;
	for(uint32_t b=0;b<FLASHDISK_BLOCKS;b++)
		num += (uint32_t)(block_free(b) && isErased[b]);
	return num;
}

uint32_t flashdisk_used(void)
{
	uint32_t sum = 0;
	for(uint32_t b=0;b<FLASHDISK_BLOCKS;b++)
		sum += valid[b];
	return sum * 100u / ((FLASHDISK_BLOCKS - SPARE) * (BLOCK - BLOCK / 8));
}

int flashdisk_write(const uint32_t sector, const uint8_t* data)
{
	static uint8_t content[FLASHDISK_SECTOR] __attribute__((aligned(4)));
	static uint8_t copied[FLASHDISK_SECTOR] __attribute__((aligned(4)));
	if(sector >= FLASHDISK_SECTORS)
		return 0;
	if(!(wasUsed[sector / 8] & 1u << sector % 8))
	{
		uint32_t i = 0;
		while(i < FLASHDISK_SECTOR && data[i] == 0)
			i++;
		if(i == FLASHDISK_SECTOR)
			return 1;		//it reads as 0 already
	}
	Record record = { (uint16_t)sector, (uint16_t)pack(data, content), 0 };
	if(record.size == 0)
	{
		record.size = FLASHDISK_SECTOR | RAW;
		memcpy(content, data, FLASHDISK_SECTOR);
	}
	record.crc = record_crc(&record, content);
	if(map[sector] != NONE)
	{
		const Record* const old = record_at(map[sector] * 4u);
		if(old->size == record.size && old->crc == record.crc && memcmp(old + 1, content, record.size & ~RAW) == 0)
			return 1;		//unchanged
	}
	//new content only up to a limit, so that a full disk can still be cleared
	if(map[sector] == NONE && flashdisk_used() >= 98)
		return 0;
	for(int i=0;i<2*FLASHDISK_BLOCKS && blocks_free() < SPARE;i++)
		if(!block_empty(copied))
			break;
	return record_add(&record, content);
}

void flashdisk_forget(const uint32_t sector)
{
	if(sector < FLASHDISK_SECTORS && map[sector] != NONE)
		map_set(sector, 0, 0);
}

int flashdisk_tidy(void)
{
	for(uint32_t b=0;b<FLASHDISK_BLOCKS;b++)
		if(block_free(b) && !isErased[b])
			return block_erase(b);
	return 0;
}
