/*
 * The LXR's hardware in the browser: its main loop, timer, audio output and SD card (a disk in memory). The LXR's
 * sources are compiled unchanged; this file replaces main.c, the interrupts and the drivers.
 *
 * Copyright (C) 2026 OLXR2+boris contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "main.h"
#include "lcd.h"
#include "fatfs.h"
#include "diskio.h"
#include "ff_gen_drv.h"
#include "config.h"
#include "menu/menu.h"
#include "menu/copyClearTools.h"
#include "buttonHandler.h"
#include "ledHandler.h"
#include "Preset/PresetManager.h"
#include "Soundengine/Soundengine.h"
#include "Soundengine/AudioCodecManager.h"
#include "Soundengine/SampleStream.h"
#include "Soundengine/SampleMemory.h"
#include "Soundengine/Sequencer/sequencer.h"
#include "Soundengine/Sequencer/MikadoGenerator.h"
#include "Soundengine/MIDI/Uart.h"
#include "Soundengine/USB/usb_audio.h"
#include "Soundengine/USB/usb_card.h"
#include "IO/adcPots.h"
#include "../src/fm1.h"
#include "../src/font.h"
#include "../src/fm1_files.h"
#include <string.h>
#include <stdio.h>

#define EXPORT(name) __attribute__((export_name(name)))
#define SAMPLE_RATE		44100
#define TICKS_PER_SECOND	4000		//systick_ticks: TIM14 of the LXR
#define NUM_SECTORS		32768u		//16 MB
#define SECTOR			512u

//----------------------------------------------------------------------- registers, HAL
__attribute__((aligned(32))) uint8_t fm1_periph[0x40000], fm1_ahb2[0x80000], fm1_core[0x10000];
__attribute__((aligned(32))) uint8_t fm1_waveFlash[SAMPLE_MEMORY_SIZE];
uint32_t SystemCoreClock = 216000000;
volatile uint32_t systick_ticks;
TIM_HandleTypeDef htim2;
UART_HandleTypeDef huart3;
SD_HandleTypeDef hsd1;
RNG_HandleTypeDef hrng;
extern float adc_faderValues[6];
//(AudioCodecManager.c defines CodecInit() without the argument it is called with, which WebAssembly doesn't allow)
int16_t dma_buffer[OUTPUT_DMA_SIZE*4];
int16_t dma_buffer2[OUTPUT_DMA_SIZE*4];
volatile uint8_t bCurrentSampleValid;
int CodecInit(int sampleRate)	{ (void)sampleRate; return 0; }

uint32_t HAL_GetTick(void)			{ return systick_ticks / (TICKS_PER_SECOND / 1000); }
void HAL_Delay(uint32_t ms)			{ (void)ms; }	//waits only show messages: nothing to wait for
uint32_t HAL_RCC_GetHCLKFreq(void)	{ return SystemCoreClock; }
//the audio interrupt during card access: the memory disk is fast enough without it
HAL_StatusTypeDef HAL_TIM_Base_Start_IT(TIM_HandleTypeDef* t)	{ (void)t; return HAL_ERROR; }
HAL_StatusTypeDef HAL_TIM_Base_Stop_IT(TIM_HandleTypeDef* t)	{ (void)t; return HAL_OK; }
static uint32_t rng_state = 0x1234567;
HAL_StatusTypeDef HAL_RNG_GenerateRandomNumber(RNG_HandleTypeDef* r, uint32_t* value)
{
	(void)r;
	rng_state ^= rng_state << 13;
	rng_state ^= rng_state >> 17;
	rng_state ^= rng_state << 5;
	*value = rng_state;
	return HAL_OK;
}
uint32_t HAL_RNG_GetRandomNumber(RNG_HandleTypeDef* r)
{
	uint32_t value;
	HAL_RNG_GenerateRandomNumber(r, &value);
	return value;
}

//the flash with the wavetables
HAL_StatusTypeDef HAL_FLASH_Unlock(void)	{ return HAL_OK; }
HAL_StatusTypeDef HAL_FLASH_Lock(void)		{ return HAL_OK; }
HAL_StatusTypeDef HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef* erase, uint32_t* error)
{
	(void)erase;
	memset(fm1_waveFlash, 0xFF, sizeof(fm1_waveFlash));
	*error = 0xFFFFFFFFu;
	return HAL_OK;
}
HAL_StatusTypeDef HAL_FLASH_Program(uint32_t type, uint32_t address, uint64_t data)
{
	(void)type;
	const uint32_t word = (uint32_t)data;
	if(address < (uint32_t)fm1_waveFlash || address + 4 > (uint32_t)fm1_waveFlash + sizeof(fm1_waveFlash))
		return HAL_ERROR;
	memcpy((void*)address, &word, 4);
	return HAL_OK;
}

//only the dialog "SD card to USB?" asks directly and waits for a click: it gets one, there is no USB here
uint8_t encode_readButton(void)
{
	static uint8_t button;
	return button ^= 1;
}
int8_t encode_read4(void)	{ return 0; }

//----------------------------------------------------------------------- MIDI: the LXR's USB MIDI is the page's
#define MIDI_OUT_SIZE	256
static uint8_t midiOut[MIDI_OUT_SIZE][4];	//length, message
static uint32_t midiOutNum;
void usb_process(void)	{}
void usb_sendMidi(MidiMsg msg)
{
	if(midiOutNum >= MIDI_OUT_SIZE || msg.status < 0x80)
		return;
	const uint8_t kind = msg.status & 0xF0;
	uint8_t* const out = midiOut[midiOutNum++];
	out[0] = kind == PROG_CHANGE || kind == CHANNEL_PRESSURE ? 2 : kind != 0xF0 || msg.status == MIDI_SONG_POSITION_POINTER ? 3
			: msg.status == MIDI_MTC_QFRAME || msg.status == MIDI_SONG_SEL ? 2 : 1;
	out[1] = msg.status;
	out[2] = msg.data1 & 0x7F;
	out[3] = msg.data2 & 0x7F;
}
EXPORT("midi_out") uint8_t* web_midiOut(void)	{ return midiOut[0]; }
/** messages since the last call */
EXPORT("midi_outCount") uint32_t web_midiOutCount(void)
{
	const uint32_t num = midiOutNum;
	midiOutNum = 0;
	return num;
}
/** toSelected: notes play the selected voice at their pitch, whatever channels and `nte` are set on the LXR, everything else arrives on its global
 *  channel. Otherwise the message goes to the voices with its channel, like on the LXR */
EXPORT("midi_in") void web_midiIn(uint32_t status, uint32_t data1, uint32_t data2, int toSelected)
{
	MidiMsg msg = { .status = (uint8_t)status, .data1 = data1 & 0x7F, .data2 = data2 & 0x7F, .bits = { .source = midiSourceUSB, .length = 2 } };
	const uint8_t voice = menu_getActiveVoice();
	uint8_t* const only = &activeParameters[PAR_MIDI_NOTE1 + voice];	//the one note that plays the voice, 0: any
	const uint8_t onlyNote = *only;
	uint8_t channels[7];
	memcpy(channels, midi_MidiChannels, sizeof(channels));
	if(toSelected && status < 0xF0)
	{
		uint8_t channel = midi_MidiChannels[7];
		if((status & 0xE0) == NOTE_OFF)		//(note on, too)
		{
			*only = 0;
			channel = channels[voice];
			for(uint8_t i=0;i<sizeof(channels);i++)
				if(i != voice)
					midi_MidiChannels[i] = 0xFF;
		}
		msg.status = (uint8_t)((status & 0xF0) | channel);
	}
	midiParser_parseMidiMessage(msg);
	memcpy(midi_MidiChannels, channels, sizeof(channels));
	*only = onlyNote;
}

//----------------------------------------------------------------------- USB audio: not connected
void usbAudio_setLayout(uint8_t layout)	{ (void)layout; }
uint8_t usbAudio_isStereo(void)	{ return 0; }
void usbAudio_setCard(uint8_t on)	{ (void)on; }
uint8_t usbAudio_isCardConnected(void)	{ return 0; }
void usbAudio_task(void)	{}
void usbAudio_poll(void)	{}
const int16_t* usbAudio_receive(uint32_t frames)	{ (void)frames; return NULL; }
int16_t* usbAudio_beginSend(uint32_t frames)	{ (void)frames; return NULL; }
void usbAudio_endSend(uint32_t frames)	{ (void)frames; }
void usbCard_start(uint8_t* buffer, uint32_t size)	{ (void)buffer; (void)size; }
uint8_t usbCard_isEjected(void)	{ return 1; }
uint8_t usbCard_wasRemoved(void)	{ return 0; }
uint8_t usbCard_wasActive(void)	{ return 0; }

//----------------------------------------------------------------------- card
static uint8_t disk[NUM_SECTORS * SECTOR];
static uint8_t disk_changed[NUM_SECTORS];

uint8_t BSP_SD_IsDetected(void)	{ return SD_PRESENT; }
static DSTATUS ram_status(BYTE lun)	{ (void)lun; return 0; }
static DRESULT ram_read(BYTE lun, BYTE* data, DWORD sector, UINT num)
{
	(void)lun;
	if(sector >= NUM_SECTORS || num > NUM_SECTORS - sector)
		return RES_PARERR;
	memcpy(data, &disk[sector * SECTOR], num * SECTOR);
	return RES_OK;
}
static DRESULT ram_write(BYTE lun, const BYTE* data, DWORD sector, UINT num)
{
	(void)lun;
	if(sector >= NUM_SECTORS || num > NUM_SECTORS - sector)
		return RES_PARERR;
	memcpy(&disk[sector * SECTOR], data, num * SECTOR);
	memset(&disk_changed[sector], 1, num);
	return RES_OK;
}
static DRESULT ram_ioctl(BYTE lun, BYTE command, void* data)
{
	(void)lun;
	if(command == GET_SECTOR_COUNT)
		*(DWORD*)data = NUM_SECTORS;
	else if(command == GET_SECTOR_SIZE)
		*(WORD*)data = SECTOR;
	else if(command == GET_BLOCK_SIZE)
		*(DWORD*)data = 1;
	return RES_OK;
}
const Diskio_drvTypeDef SD_Driver = { ram_status, ram_status, ram_read, ram_write, ram_ioctl };

//the engine stream reads around FatFs
void BSP_SD_ReadCpltCallback(void);
HAL_SD_CardStateTypeDef HAL_SD_GetCardState(SD_HandleTypeDef* h)	{ (void)h; return HAL_SD_CARD_TRANSFER; }
HAL_StatusTypeDef HAL_SD_Abort(SD_HandleTypeDef* h)	{ (void)h; return HAL_OK; }
HAL_StatusTypeDef HAL_SD_ReadBlocks_DMA(SD_HandleTypeDef* h, uint8_t* data, uint32_t block, uint32_t num)
{
	(void)h;
	if(ram_read(0, data, block, num) != RES_OK)
		return HAL_ERROR;
	BSP_SD_ReadCpltCallback();
	return HAL_OK;
}

EXPORT("disk_data") uint8_t* web_disk(void)	{ return disk; }
EXPORT("disk_sectors") uint32_t web_diskSectors(void)	{ return NUM_SECTORS; }
/** next sector >= from that was written since it was asked for last, -1: none */
EXPORT("disk_nextChanged") int32_t web_nextChanged(uint32_t from)
{
	for(;from < NUM_SECTORS;from++)
		if(disk_changed[from])
		{
			disk_changed[from] = 0;
			return (int32_t)from;
		}
	return -1;
}

static FRESULT mount(void)
{
	MX_FATFS_ReInit();
	return f_mount((FATFS*)&SDFatFS, (TCHAR const*)SDPath, 1);
}
/** an empty disk for files from an LXR's card */
EXPORT("disk_format") int web_format(void)
{
	static BYTE work[4096];
	MX_FATFS_Init();
	const FRESULT res = f_mkfs("", FM_ANY, 0, work, sizeof(work));
	return res != FR_OK ? (int)res : (int)mount();
}
/** mounts the disk, formats it if it is empty. Returns 1 if there is no folder "wavetable" on it */
EXPORT("disk_lacksWaves") int web_lacksWaves(void)
{
	MX_FATFS_Init();
	FRESULT res = mount();
	if(res == FR_NO_FILESYSTEM)
		res = (FRESULT)web_format();
	DIR dir;
	FILINFO info;
	if(res != FR_OK || f_opendir(&dir, "/") != FR_OK)
		return 0;
	int lacks = 1;
	while(lacks && f_readdir(&dir, &info) == FR_OK && info.fname[0])
		lacks = !((info.fattrib & AM_DIR) && strncmp(info.fname, "WAVETA", 6) == 0);	//(as SampleMemory.c)
	f_closedir(&dir);
	return lacks;
}
static uint8_t transfer[65536];
static char transferPath[128];
static FIL transferFile;
EXPORT("transfer_data") uint8_t* web_transferData(void)	{ return transfer; }
EXPORT("transfer_path") char* web_transferPath(void)	{ return transferPath; }
EXPORT("transfer_mkdir") int web_mkdir(void)	{ return f_mkdir(transferPath); }
EXPORT("transfer_exists") int web_exists(void)
{
	FILINFO info;
	return f_stat(transferPath, &info) == FR_OK;
}
/** deletes the file if it has this size. Returns 1 if it did */
EXPORT("transfer_remove") int web_remove(uint32_t size)
{
	FILINFO info;
	return f_stat(transferPath, &info) == FR_OK && info.fsize == size && f_unlink(transferPath) == FR_OK;
}
EXPORT("transfer_open") int web_open(void)	{ return f_open(&transferFile, transferPath, FA_CREATE_ALWAYS | FA_WRITE); }
EXPORT("transfer_write") int web_write(uint32_t size)
{
	UINT written;
	const FRESULT res = f_write(&transferFile, transfer, size, &written);
	return res != FR_OK ? (int)res : written != size;
}
EXPORT("transfer_close") int web_close(void)	{ return f_close(&transferFile); }

//----------------------------------------------------------------------- projects: src/fm1_files.c
static uint8_t files_in[FILES_MESSAGE], files_out[FILES_MESSAGE];
uint8_t* files_part(uint32_t part)
{
	static uint8_t file[FILES_PARTS][FILES_PART];
	return file[part];
}
uint8_t files_isLocked(void)	{ return 0; }
uint8_t files_used(void)		{ return 0; }
EXPORT("files_request") uint8_t* web_filesRequest(void)	{ return files_in; }
EXPORT("files_answer") uint8_t* web_filesAnswer(void)	{ return files_out; }
EXPORT("files") uint32_t web_files(uint32_t size)	{ return fm1_files(files_in, size, files_out); }
/** opens a project like the menu does. Places without a file are empty (the LXR leaves there what was open before), and get files:
 *  a project of an FM-1 has 32 patterns and kits, an LXR-02 has 64 */
EXPORT("project_open") int web_projectOpen(uint32_t project)
{
	char name[8];
	if(project >= NUM_KIT_SLOTS)
		return FR_INVALID_NAME;
	seq_setRunning(0);
	memcpy(name, savefileNames[project][PROJECT_NAMES], sizeof(name));
	preset_createProject((uint8_t)project);
	memcpy(savefileNames[project][PROJECT_NAMES], name, sizeof(name));
	FRESULT res = preset_loadProject((uint8_t)project, 1);
	if(res == FR_OK)
	{
		menu_loadedPresetNr[CURRENT_PROJECT] = menu_selectedPresetNr[SAVE_TYPE_PROJECT] = (uint8_t)project;
		res = preset_saveProject((uint8_t)project);
	}
	led_updateSeqLeds();
	menu_repaintAll();
	return res;
}

//----------------------------------------------------------------------- screen
static uint32_t screen[FM1_SCREEN * FM1_SCREEN];
void fm1_fill(int x, int y, int w, int h, uint16_t colour)
{
	const uint32_t r = (uint32_t)(colour >> 11) * 255 / 31, g = (uint32_t)(colour >> 5 & 63) * 255 / 63, b = (uint32_t)(colour & 31) * 255 / 31;
	const uint32_t rgba = 0xFF000000u | b << 16 | g << 8 | r;
	for(int j=y < 0 ? 0 : y;j<y+h && j<FM1_SCREEN;j++)
		for(int i=x < 0 ? 0 : x;i<x+w && i<FM1_SCREEN;i++)
			screen[j * FM1_SCREEN + i] = rgba;
}
EXPORT("screen_data") uint32_t* web_screen(void)	{ return screen; }
EXPORT("screen_update") int web_screenUpdate(void)	{ return fm1_screenUpdate(); }

//----------------------------------------------------------------------- panel
EXPORT("button") void web_button(int button, int isPressed)	{ fm1_button((uint8_t)button, (uint8_t)isPressed); }
EXPORT("encoder") void web_encoder(int encoder, int steps)	{ fm1_encoder((uint8_t)encoder, (int8_t)steps); }
EXPORT("light") int web_light(int button)	{ return fm1_isLit((uint8_t)button); }
EXPORT("lcd_text") char* web_lcdText(void)	{ return fm1_lcd[0]; }
/** the cursor as in fm1_lcdCursor, -1 while the text is being changed */
EXPORT("lcd_state") int web_lcdState(void)	{ return fm1_menuLayout() == FM1_LAYOUT_WAIT ? -1 : fm1_lcdCursor; }
EXPORT("font") const uint8_t* web_font(void)	{ return fm1_font[0]; }
/** the LXR's faders of voice 1-6 (7 plays with 6), 0..1; the same curve as in adc_checkFaders() */
EXPORT("fader") void web_fader(int fader, float value)
{
	if(fader >= 0 && fader < 6)
		adc_faderValues[fader] = value < 0.01f ? 0.f : value * value;
}

//----------------------------------------------------------------------- main loop
/** like the LXR's main() up to its loop. The disk is either empty (all 0) or holds an LXR's files */
EXPORT("boot") int web_boot(uint32_t seed)
{
	rng_state = seed | 1;
	htim2.Instance = TIM2;
	huart3.Instance = USART3;
	hsd1.State = HAL_SD_STATE_READY;
	//cables in both sockets of stereo output 1: the FM-1 has one stereo output, everything plays there
	switch_l1_GPIO_Port->IDR |= switch_l1_Pin;
	switch_r1_GPIO_Port->IDR |= switch_r1_Pin;
	//one flash bank: otherwise the LXR loads no wavetables
	FLASH->OPTCR |= FLASH_OPTCR_nDBANK;
	//the FM-1 has no faders: full volume
	for(int i=0;i<6;i++)
		adc_faderValues[i] = 1.f;

	//The LXR measures a part when the voice is first heard, but loads the file before that: a part of 0 frames, and a division
	//by it. Its processor makes that 0, WebAssembly stops
	sampleStream.part = SAMPLE_WHOLE;

	menu_init();
	MX_FATFS_Init();
	int isNew = 0;
	FRESULT res = mount();
	if(res == FR_NO_FILESYSTEM)
	{
		isNew = 1;
		res = (FRESULT)web_format();
	}
	if(res != FR_OK)
		return (int)res;

	FILINFO info;
	soundengine_init();
	if(isNew || f_stat("/proj00", &info) != FR_OK)
	{
		//a new card: project 1 with the start kit in all places
		f_mkdir("/proj00");
		f_chdir("/proj00");
		preset_createProject(0);
		preset_saveProject(0);
	}
	f_chdir("/proj00");
	if(!preset_loadGlobals())
	{
		preset_loadDefaultGlobals();
		menu_sendAllGlobals();
	}
	morphParameters = mainParameters[0];
	for(uint8_t i=0;i<NUM_KIT_SLOTS;i++)
		preset_loadProjectNames(i);
	f_chdir("/proj00");
	uint8_t project;
	preset_loadLastUsedProjectNrFromSD(&project);
	res = preset_loadProject(project, 0);
	if(res != FR_OK)
		menu_showSdError(res);
	else
		menu_loadedPresetNr[CURRENT_PROJECT] = menu_selectedPresetNr[SAVE_TYPE_PROJECT] = project;

	initMidiUart();
	buttonHandler_init();
	preset_initTmpFolder();
	loadTmpFolderFiles();
	preset_LoadTmpKit();
	preset_LoadTmpPat();
	led_updateSeqLeds();
	sampleStream_scan();
	menu_loadChangedWaves();
	preset_resetAllSaveTimers();
	lcd_process_display_interrupt = 1;
	menu_repaintAll();
	return 0;
}

static void mainLoop(void)
{
	if(mikado_process())
		led_updateSeqLeds();
	soundengine_process();
	sampleStream_task();
	buttonHandler_tick();
	menu_parseEncoder(0, fm1_isPushed());
	if(lcd_process_display_interrupt)
		menu_uiTick();
	led_tickHandler();
	soundengine_process();
	uart_processMidi();
	preset_processTimer();
	//(no screensaver_check(): it protects the LXR's OLED)
}

/** renders the next block and returns it: OUTPUT_DMA_SIZE frames, 16 bit stereo */
EXPORT("block_size") int web_blockSize(void)	{ return OUTPUT_DMA_SIZE; }
EXPORT("render") int16_t* web_render(void)
{
	static uint32_t ticks;
	static uint8_t half;
	half ^= 1;
	bCurrentSampleValid = half;
	for(ticks += OUTPUT_DMA_SIZE * TICKS_PER_SECOND;ticks >= SAMPLE_RATE;ticks -= SAMPLE_RATE)
	{
		systick_ticks++;
		DWT->CYCCNT += SystemCoreClock / TICKS_PER_SECOND;
		if(lcd_process_display_interrupt)
			for(int i=0;i<4;i++)
				menu_tick();
		mainLoop();
	}
	while(bCurrentSampleValid != SAMPLE_VALID)
		mainLoop();
	return &dma_buffer2[half * OUTPUT_DMA_SIZE * 2];
}
