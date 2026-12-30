/*
 * The projects for the computer: the web page lists, reads and writes them, in its own memory or over USB MIDI in an FM-1.
 *
 * Copyright (C) 2026 OLXR2+boris contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */
#ifndef FM1_FILES_H
#define FM1_FILES_H
#include <stdint.h>

#define FILES_PART		512u				//of a file, in one request
#define FILES_PARTS		10u					//the largest file that can be written has so many
#define FILES_MESSAGE	(FILES_PART + 32u)	//request and answer

/** answers a request. in: size bytes, out: FILES_MESSAGE. Returns the size of the answer. (web/projects.js has the other side) */
uint32_t fm1_files(const uint8_t* in, uint32_t size, uint8_t* out);

#define FILES_PACKED	(((FILES_MESSAGE + 4u) * 8u + 6u) / 7u)
/** the same with a sum and in 7 bits, for SysEx. Returns 0 if the message is damaged */
uint32_t fm1_filesPacked(const uint8_t* in, uint32_t size, uint8_t* out);

//given by platform.c
/** memory for one part of the file that is being written. What it holds may be lost at any time: it is checked */
uint8_t* files_part(uint32_t part);
/** 1: the sequencer runs, and the files must wait */
uint8_t files_isLocked(void);
/** how full the memory is in %, 0 if it doesn't matter */
uint8_t files_used(void);
#endif
