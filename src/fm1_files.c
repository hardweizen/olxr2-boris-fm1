/*
 * The projects for the computer, see fm1_files.h. Each request stands alone, so a lost one can be repeated.
 * A project is written into a new folder that takes the place of the old one at the end, like presetManager.c saves it.
 *
 * Copyright (C) 2026 OLXR2+boris contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "fm1_files.h"
#include "main.h"
#include "fatfs.h"
#include "menu/menu.h"
#include "Soundengine/Sequencer/sequencer.h"
#include "Preset/PresetManager.h"
#include <string.h>
#include <stdio.h>

//requests: kind, project (0..), then what is said there. Answers: FilesResult, then
enum { FILES_HELLO,		//version of this (1), number of projects, number of patterns, % used
	FILES_NAME,			//1 if there is such a project, its name (8)
	FILES_LIST,			//from (2): entries from that one on: size (4), name (12)
	FILES_READ,			//offset (4), name (12): the data
	FILES_BEGIN,		//an empty new folder
	FILES_PUT,			//part (1), data: into the memory
	FILES_WRITE,		//size (4), sum (4), name (12): from the memory into the new folder
	FILES_END };		//the new folder becomes the project
typedef enum { FILES_OK, FILES_ERROR, FILES_LOCKED, FILES_FULL, FILES_DAMAGED } FilesResult;
#define NAME	12u

FRESULT empty_directory(char* path);

static uint32_t get32(const uint8_t* in)	{ return in[0] | (uint32_t)in[1] << 8 | (uint32_t)in[2] << 16 | (uint32_t)in[3] << 24; }
static void put32(uint8_t* out, const uint32_t value)
{
	for(uint32_t i=0;i<4;i++)
		out[i] = (uint8_t)(value >> 8 * i);
}
//CRC-32, to be continued with its result
static uint32_t sum_add(uint32_t sum, const uint8_t* data, uint32_t size)
{
	sum = ~sum;
	while(size--)
	{
		sum ^= *data++;
		for(uint32_t i=0;i<8;i++)
			sum = sum >> 1 ^ (sum & 1 ? 0xEDB88320u : 0);
	}
	return ~sum;
}

//a file name of a project folder, nothing that leads out of it
static uint8_t file_path(char* path, const char* folder, const uint8_t* name)
{
	char text[NAME + 1];
	memcpy(text, name, NAME);
	text[NAME] = 0;
	if(text[0] == 0 || text[0] == '.')
		return 0;
	for(uint32_t i=0;i<NAME;i++)
		if(text[i] == '/' || text[i] == '\\' || text[i] == ':')
			return 0;
	sprintf(path, "%s/%s", folder, text);
	return 1;
}
static FRESULT folder_remove(const char* folder)
{
	char path[64];		//(as empty_directory() wants it)
	FILINFO info;
	FRESULT res = f_stat(folder, &info);
	if(res != FR_OK)
		return res == FR_NO_FILE ? FR_OK : res;
	strcpy(path, folder);
	res = empty_directory(path);
	return res != FR_OK ? res : f_unlink(folder);
}
static FRESULT file_write(const char* path, const uint32_t size)
{
	FIL file;
	UINT written;
	FRESULT res = f_open(&file, path, FA_CREATE_ALWAYS | FA_WRITE);
	if(res != FR_OK)
		return res;
	for(uint32_t at=0;at<size && res==FR_OK;at+=FILES_PART)
	{
		const UINT n = size - at < FILES_PART ? size - at : FILES_PART;
		res = f_write(&file, files_part(at / FILES_PART), n, &written);
		if(res == FR_OK && written != n)
			res = FR_DENIED;	//no room
	}
	const FRESULT closed = f_close(&file);
	return res != FR_OK ? res : closed;
}

uint32_t fm1_files(const uint8_t* in, const uint32_t size, uint8_t* out)
{
	const uint8_t project = in[1];
	char folder[12], newFolder[12], oldFolder[12], path[32];
	FILINFO info;
	FRESULT res = FR_OK;
	uint32_t length = 1;
	out[0] = FILES_ERROR;
	if(size < 2 || project >= NUM_KIT_SLOTS)
		return 1;
	if(files_isLocked())
	{
		out[0] = FILES_LOCKED;
		return 1;
	}
	//(the names of presetManager.c)
	sprintf(folder, "/proj%02d", project);
	sprintf(newFolder, "/proj%02dn", project);
	sprintf(oldFolder, "/proj%02do", project);
	const uint8_t* const args = &in[2];
	const uint32_t num = size - 2;
	uint8_t used = 0;

	switch(in[0])
	{
	case FILES_HELLO:
		out[1] = 1;
		out[2] = NUM_KIT_SLOTS;
		out[3] = NUM_PATTERN;
		out[4] = files_used();
		length = 5;
		break;

	case FILES_NAME:
		sprintf(path, "%s/prj.nfo", folder);
		out[1] = f_stat(path, &info) == FR_OK;
		memcpy(&out[2], savefileNames[project][PROJECT_NAMES], 8);
		length = 10;
		break;

	case FILES_LIST:
	{
		DIR dir;
		if(num < 2)
			return 1;
		uint32_t skip = args[0] | (uint32_t)args[1] << 8;
		res = f_opendir(&dir, folder);
		if(res != FR_OK)
			break;
		while(length + 4 + NAME <= FILES_PART && (res = f_readdir(&dir, &info)) == FR_OK && info.fname[0])
		{
			if(info.fattrib & AM_DIR || (skip && skip--))
				continue;
			put32(&out[length], info.fsize);
			memset(&out[length + 4], 0, NAME);
			memcpy(&out[length + 4], info.fname, strlen(info.fname) < NAME ? strlen(info.fname) : NAME);
			length += 4 + NAME;
		}
		f_closedir(&dir);
		break;
	}
	case FILES_READ:
	{
		FIL file;
		UINT n = 0;
		if(num < 4 + NAME || !file_path(path, folder, &args[4]))
			return 1;
		res = f_open(&file, path, FA_OPEN_EXISTING | FA_READ);
		if(res != FR_OK)
			break;
		res = f_lseek(&file, get32(args));
		if(res == FR_OK)
			res = f_read(&file, &out[1], FILES_PART, &n);
		f_close(&file);
		length += n;
		break;
	}
	case FILES_BEGIN:
		//a save that was interrupted between its renames: the new folder is the project (presetManager.c finishes that)
		preset_loadProjectNames(project);
		f_chdir("/");
		res = folder_remove(newFolder);
		if(res == FR_OK)
			res = folder_remove(oldFolder);
		//(without /projNN the unfinished new folder would be taken for the project)
		if(res == FR_OK && f_stat(folder, &info) == FR_NO_FILE)
			res = f_mkdir(folder);
		if(res == FR_OK)
			res = f_mkdir(newFolder);
		preset_initTmpFolder();
		break;

	case FILES_PUT:
		if(num < 1 || num > 1 + FILES_PART || args[0] >= FILES_PARTS)
			return 1;
		memcpy(files_part(args[0]), &args[1], num - 1);
		break;

	case FILES_WRITE:
	{
		if(num < 8 + NAME || !file_path(path, newFolder, &args[8]) || f_stat(newFolder, &info) != FR_OK)
			return 1;
		const uint32_t bytes = get32(args);
		uint32_t sum = 0;
		if(bytes > FILES_PART * FILES_PARTS)
			return 1;
		for(uint32_t at=0;at<bytes;at+=FILES_PART)
			sum = sum_add(sum, files_part(at / FILES_PART), bytes - at < FILES_PART ? bytes - at : FILES_PART);
		if(sum != get32(&args[4]))
		{
			out[0] = FILES_DAMAGED;
			return 1;
		}
		res = file_write(path, bytes);
		used = files_used();
		if(res != FR_OK)
		{
			folder_remove(newFolder);
			f_unlink(folder);		//only if it is empty
		}
		break;
	}
	case FILES_END:
		//repeated, because the answer was lost
		if(f_stat(newFolder, &info) == FR_NO_FILE)
		{
			res = f_stat(folder, &info);
			break;
		}
		f_chdir("/");
		res = f_rename(folder, oldFolder);
		if(res == FR_OK)
			res = f_rename(newFolder, folder);
		if(res == FR_OK)
		{
			folder_remove(oldFolder);
			preset_loadProjectNames(project);
			menu_repaintAll();
		}
		else
			f_rename(oldFolder, folder);
		preset_initTmpFolder();
		break;

	default:
		return 1;
	}
	out[0] = res == FR_OK ? FILES_OK : res == FR_DENIED || used >= 98 ? FILES_FULL : FILES_ERROR;
	return res == FR_OK ? length : 1;
}

//seven bytes become eight: first their highest bits, then the rest of each
uint32_t fm1_filesPacked(const uint8_t* in, const uint32_t size, uint8_t* out)
{
	uint8_t message[FILES_MESSAGE + 4], answer[FILES_MESSAGE + 4];
	uint32_t length = 0, packed = 0;
	for(uint32_t i=0;i<size;i++)
	{
		if(i % 8 == 0)
			continue;
		if(length == sizeof(message))
			return 0;
		message[length++] = (uint8_t)(in[i] | (in[i & ~7u] >> (i % 8 - 1) & 1) << 7);
	}
	if(length < 6 || sum_add(0, message, length - 4) != get32(&message[length - 4]))
		return 0;
	length = fm1_files(message, length - 4, answer);
	put32(&answer[length], sum_add(0, answer, length));
	length += 4;
	for(uint32_t i=0;i<length;i++)
	{
		if(i % 7 == 0)
			out[packed++] = 0;
		out[packed - 1 - i % 7] |= (uint8_t)(answer[i] >> 7 << i % 7);
		out[packed++] = answer[i] & 0x7F;
	}
	return packed;
}
