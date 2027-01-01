/*
 * The LXR's hardware on the FM-1: takes the place of its main.c, interrupts and drivers, like web/platform.c in the
 * browser. Sequencer and sound run in the FM-1's audio interrupt, one block of 64 frames after the other. Buttons and knobs
 * are handled in the main loop with that interrupt kept out, so that they never interrupt each other, as on the LXR.
 *
 * The card is a disk in the flash (flashdisk.c). Each access lets the interrupt in: it then plays on without the menu, or is
 * silent, just as the LXR's own interrupt during card access.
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
#include "tusb_config.h"
#include "Soundengine/CpuMeter.h"
#include "IO/adcPots.h"
#include "fm1.h"
#include "lxr.h"
#include "flashdisk.h"
#include "fm1_files.h"
#include <stdio.h>
#include <string.h>

#define SAMPLE_RATE		44100
#define TICKS_PER_SECOND	4000		//systick_ticks: TIM14 of the LXR

//----------------------------------------------------------------------- registers, HAL
GPIO_TypeDef fm1_gpio[5];
EXTI_TypeDef fm1_exti;
FLASH_TypeDef fm1_flash;
FPU_Type fm1_fpu;
TIM_TypeDef fm1_tim2;
USART_TypeDef fm1_usart3;
uint32_t SystemCoreClock = 216000000;
volatile uint32_t systick_ticks;
volatile int error;
TIM_HandleTypeDef htim2;
UART_HandleTypeDef huart3;
SD_HandleTypeDef hsd1;
RNG_HandleTypeDef hrng;
extern float adc_faderValues[6];
int16_t dma_buffer[OUTPUT_DMA_SIZE*4];
int16_t dma_buffer2[OUTPUT_DMA_SIZE*4];
volatile uint8_t bCurrentSampleValid;
int CodecInit()	{ return 0; }

DWT_Type* fm1_dwt(void)
{
	//only the first registers: the whole block would be 4 KB of RAM
	static uint32_t dwt[offsetof(DWT_Type, CYCCNT) / 4 + 1];
	*(volatile uint32_t*)&dwt[offsetof(DWT_Type, CYCCNT) / 4] = app_ticks24() * 9;	//24 -> 216 MHz
	return (DWT_Type*)dwt;
}
uint32_t HAL_GetTick(void)			{ return systick_ticks / (TICKS_PER_SECOND / 1000); }
uint32_t HAL_RCC_GetHCLKFreq(void)	{ return SystemCoreClock; }
static uint32_t rng_state;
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
HAL_StatusTypeDef HAL_FLASH_Unlock(void)	{ return HAL_ERROR; }
HAL_StatusTypeDef HAL_FLASH_Lock(void)		{ return HAL_OK; }
HAL_StatusTypeDef HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef* erase, uint32_t* err)	{ (void)erase; *err = 0; return HAL_ERROR; }
HAL_StatusTypeDef HAL_FLASH_Program(uint32_t type, uint32_t address, uint64_t data)	{ (void)type; (void)address; (void)data; return HAL_ERROR; }

//only the dialog "Memory to USB?" asks directly
static volatile uint8_t card_isPushed;
uint8_t encode_readButton(void)	{ return card_isPushed; }
int8_t encode_read4(void)	{ return 0; }

//----------------------------------------------------------------------- the main loop and the audio interrupt
/** what the interrupt does: everything; sequencer and sound, while the main loop waits for the flash; or nothing */
enum { AUDIO_ALL, AUDIO_BACKGROUND, AUDIO_SILENT };
static volatile uint8_t audioMode;
static volatile uint8_t isRendering;
static uint8_t isBackground;		//the LXR has started its audio interrupt
static uint8_t isBusy;				//the main loop works in the LXR
static uint32_t busyLock;
volatile uint32_t lxr_renderCount;

HAL_StatusTypeDef HAL_TIM_Base_Start_IT(TIM_HandleTypeDef* t)
{
	(void)t;
	if(isBackground)
		return HAL_ERROR;
	isBackground = 1;
	return HAL_OK;
}
HAL_StatusTypeDef HAL_TIM_Base_Stop_IT(TIM_HandleTypeDef* t)	{ (void)t; isBackground = 0; return HAL_OK; }

static void busy_begin(void)
{
	busyLock = app_lock();
	isBackground = 0;
	isBusy = 1;
}
static void card_recover(void);
static uint8_t card_hasFailed;		//something couldn't be written
static void busy_end(void)
{
	if(card_hasFailed)
		card_recover();
	isBusy = 0;
	audioMode = AUDIO_ALL;
	app_unlock(busyLock);
}
//around everything that takes long: the interrupt may run. (Before the start of the sound there is none)
static void wait_begin(void)
{
	if(!isBusy)
		return;
	audioMode = isBackground ? AUDIO_BACKGROUND : AUDIO_SILENT;
	app_unlock(busyLock);
}
static void wait_end(void)
{
	if(!isBusy)
		return;
	app_pump();
	busyLock = app_lock();
}

void HAL_Delay(uint32_t ms)
{
	if(!isBusy || isRendering)
		return;
	wait_begin();
	for(const uint32_t start = app_ticks24();app_ticks24() - start < ms * 24000u;)
		app_pump();
	wait_end();
}

//----------------------------------------------------------------------- card
uint8_t BSP_SD_IsDetected(void)	{ return SD_PRESENT; }
static DSTATUS disk_ready(BYTE lun)	{ (void)lun; return 0; }
static DRESULT disk_readFlash(BYTE lun, BYTE* data, DWORD sector, UINT num)
{
	(void)lun;
	if(isRendering || !flashdisk_flash(0))
		return RES_NOTRDY;
	int ok = 1;
	wait_begin();
	for(;ok && num--;sector++, data += FLASHDISK_SECTOR)
		ok = flashdisk_read(sector, data);
	wait_end();
	return ok ? RES_OK : RES_ERROR;
}
static DRESULT disk_writeFlash(BYTE lun, const BYTE* data, DWORD sector, UINT num)
{
	(void)lun;
	if(isRendering || !flashdisk_flash(0))
		return RES_NOTRDY;
	int ok = 1;
	wait_begin();
	for(;ok && num--;sector++, data += FLASHDISK_SECTOR)
		ok = flashdisk_write(sector, data);
	wait_end();
	if(!ok)
		card_hasFailed = 1;
	return ok ? RES_OK : RES_ERROR;
}
static DRESULT disk_control(BYTE lun, BYTE command, void* data)
{
	(void)lun;
	if(command == GET_SECTOR_COUNT)
		*(DWORD*)data = FLASHDISK_SECTORS;
	else if(command == GET_SECTOR_SIZE)
		*(WORD*)data = FLASHDISK_SECTOR;
	else if(command == GET_BLOCK_SIZE)
		*(DWORD*)data = 1;
	else if(command == CTRL_TRIM && !isRendering)
		for(DWORD sector=((DWORD*)data)[0];sector<=((DWORD*)data)[1];sector++)
			flashdisk_forget(sector);
	return RES_OK;
}
const Diskio_drvTypeDef SD_Driver = { disk_ready, disk_ready, disk_readFlash, disk_writeFlash, disk_control };

static FRESULT mount(void)
{
	MX_FATFS_ReInit();
	return f_mount((FATFS*)&SDFatFS, (TCHAR const*)SDPath, 1);
}
//FatFs keeps a sector that can't be written and refuses everything from then on. So start it again, and remove what was
//written of a project before the disk was full
//the flash doesn't remember which sectors were deleted: their old content would take up space again after a start
static uint8_t card_fat[2 * FLASHDISK_SECTOR];		//also for files_part()
static void card_forgetFree(void)
{
	const FATFS* const fs = (const FATFS*)&SDFatFS;
	uint8_t* const fat = card_fat;
	uint32_t loaded = 0xFFFFFFFF;
	if(fs->fs_type != FS_FAT12)
		return;
	for(uint32_t cluster=2;cluster<fs->n_fatent;cluster++)
	{
		const uint32_t at = cluster + cluster / 2, first = at / FLASHDISK_SECTOR;
		if(first != loaded && (!flashdisk_read(fs->fatbase + first, fat) || !flashdisk_read(fs->fatbase + first + 1, &fat[FLASHDISK_SECTOR])))
			return;
		loaded = first;
		const uint8_t* const entry = &fat[at % FLASHDISK_SECTOR];
		const uint32_t value = (uint32_t)entry[0] | (uint32_t)entry[1] << 8;
		if((cluster & 1 ? value >> 4 : value & 0xFFF) != 0)
			continue;
		for(uint32_t i=0;i<fs->csize;i++)
			flashdisk_forget(fs->database + (cluster - 2) * fs->csize + i);
	}
}
FRESULT empty_directory(char* path);
static void card_recover(void)
{
	card_hasFailed = 0;
	if(mount() != FR_OK)
		return;
	for(uint8_t i=0;i<NUM_KIT_SLOTS;i++)
	{
		char path[64];		//(as empty_directory() wants it)
		FILINFO info;
		sprintf(path, "/proj%02d", i);
		if(f_stat(path, &info) != FR_OK)
			continue;		//(it can be the only copy)
		strcat(path, "n");		//PROJ_NEW_SUFFIX of presetManager.c
		if(f_stat(path, &info) == FR_OK && empty_directory(path) == FR_OK)
			f_unlink(path);
	}
	preset_initTmpFolder();
	card_hasFailed = 0;
}
//like the start of the LXR's main(). 0: there are files. Otherwise it goes on without them
static FRESULT card_start(void)
{
	if(!flashdisk_flash(0))
		return FR_NOT_READY;
	flashdisk_open();
	MX_FATFS_Init();
	FRESULT res = mount();
	if(res == FR_NO_FILESYSTEM)
	{
		BYTE work[FLASHDISK_SECTOR];
		res = f_mkfs("", FM_FAT | FM_SFD, FLASHDISK_SECTOR, work, sizeof(work));
		if(res == FR_OK)
			res = mount();
	}
	if(res != FR_OK)
		return res;
	card_forgetFree();
	FILINFO info;
	if(f_stat("/proj00", &info) != FR_OK)
	{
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
	if(preset_loadProject(project, 0) == FR_OK)
		menu_loadedPresetNr[CURRENT_PROJECT] = menu_selectedPresetNr[SAVE_TYPE_PROJECT] = project;
	return FR_OK;
}

//the engine stream is not on the FM-1
HAL_SD_CardStateTypeDef HAL_SD_GetCardState(SD_HandleTypeDef* h)	{ (void)h; return HAL_SD_CARD_ERROR; }
HAL_StatusTypeDef HAL_SD_Abort(SD_HandleTypeDef* h)	{ (void)h; return HAL_OK; }
HAL_StatusTypeDef HAL_SD_ReadBlocks_DMA(SD_HandleTypeDef* h, uint8_t* data, uint32_t block, uint32_t num)
{
	(void)h; (void)data; (void)block; (void)num;
	return HAL_ERROR;
}

//----------------------------------------------------------------------- USB: MIDI and audio
void usb_process(void)	{}
void usb_sendMidi(MidiMsg msg)
{
	if(msg.status >= 0x80)
		app_midiOut(msg.status, msg.data1 & 0x7F, msg.data2 & 0x7F);
}
void lxr_midiIn(uint32_t status, uint32_t data1, uint32_t data2)
{
	MidiMsg msg = { .status = (uint8_t)status, .data1 = data1 & 0x7F, .data2 = data2 & 0x7F, .bits = { .source = midiSourceUSB, .length = 2 } };
	midiParser_parseMidiMessage(msg);
}
void usbAudio_setLayout(uint8_t layout)	{ (void)layout; }
uint8_t usbAudio_isStereo(void)	{ return 0; }
void usbAudio_task(void)	{}
static uint32_t render_frame;		//the frame of app_render()'s block that is calculated now
//what the computer plays: the LXR's channels 1+2, and the same on 3+4, which only the reverb gets
const int16_t* usbAudio_receive(uint32_t frames)
{
	static int16_t data[OUTPUT_DMA_SIZE * USB_AUDIO_FROM_HOST];
	const int32_t* in = app_usbIn();
	if(!in)
		return NULL;
	in += 2 * render_frame;
	for(uint32_t i=0;i<frames;i++)
	{
		data[4*i] = data[4*i+2] = (int16_t)(in[2*i] >> 8);
		data[4*i+1] = data[4*i+3] = (int16_t)(in[2*i+1] >> 8);
	}
	return data;
}
//8 channels for the computer: the mixer fills all of them
_Static_assert(sizeof(sampleStream_ring) >= OUTPUT_DMA_SIZE * 8 * sizeof(int32_t), "a block for the computer");
int32_t* usbAudio_beginSend(uint32_t frames)
{
	(void)frames;
	return app_usbIsRecording() ? (int32_t*)sampleStream_ring : NULL;
}
void usbAudio_endSend(uint32_t frames)	{ app_usbSend((int32_t*)sampleStream_ring, frames); }

//----------------------------------------------------------------------- memory to USB: menu_cardToUsb() of menu.c
static uint8_t card_state, card_isOn;
static uint8_t* card_buffer;	//sampleStream_ring
void usbCard_start(uint8_t* buffer, uint32_t size)	{ (void)size; card_buffer = buffer; card_state = APP_DISK_WAITING; }
void usbAudio_setCard(uint8_t on)
{
	wait_begin();
	card_isPushed = 1;		//the click that began it. (Its release comes)
	card_isOn = on;
	app_disk(on ? card_buffer : 0);
	wait_end();
}
//the interrupt runs, silent
void usbAudio_poll(void)
{
	wait_begin();
	card_state = (uint8_t)app_diskPoll();
	wait_end();
}
uint8_t usbAudio_isCardConnected(void)	{ return card_state != APP_DISK_WAITING; }
uint8_t usbCard_isEjected(void)		{ return card_state == APP_DISK_EJECTED; }
uint8_t usbCard_wasRemoved(void)	{ return 0; }
uint8_t usbCard_wasActive(void)		{ return (uint8_t)app_diskIsBusy(); }
static void card_forgetFree(void);
//the computer has deleted files, too
void fm1_cardIsBack(void)	{ card_forgetFree(); }

//----------------------------------------------------------------------- projects for the web page: src/fm1_files.c
//a file's first 4 KB where the LXR reads a pattern, the rest where card_forgetFree() reads
uint8_t* preset_filesBuffer(void);
_Static_assert((FILES_PARTS - 8) * FILES_PART <= sizeof(card_fat), "files_part()");
uint8_t* files_part(uint32_t part)
{
	return part < 8 ? preset_filesBuffer() + part * FILES_PART : &card_fat[(part - 8) * FILES_PART];
}
//writing interrupts the sound
uint8_t files_isLocked(void)	{ return seq_isRunning() || !flashdisk_flash(0); }
uint8_t files_used(void)		{ return (uint8_t)flashdisk_used(); }
uint32_t lxr_files(const uint8_t* in, uint32_t size, uint8_t* out)
{
	if(isBusy)
		return 0;
	busy_begin();
	const uint32_t length = fm1_filesPacked(in, size, out);
	busy_end();
	return length;
}

//----------------------------------------------------------------------- panel, in the main loop
#define NUM_EVENTS 64		//a power of 2
static struct { uint8_t what; int8_t value; } events[NUM_EVENTS];
static uint32_t events_in, events_out, events_time;
#define EVENT_ENCODER 0x80

static void event_put(const uint8_t what, const int8_t value)
{
	//during "Memory to USB" there is only PUSH, but what is held must be let go afterwards
	static uint64_t held;
	if(card_isOn)
	{
		if(what == FM1_KEY_0 + 25)
			card_isPushed = value != 0;
		if(what & EVENT_ENCODER || value || !(held >> what & 1))
			return;
	}
	if(!(what & EVENT_ENCODER))
		held = value ? held | 1ull << what : held & ~(1ull << what);
	if(events_in - events_out >= NUM_EVENTS)
		return;
	events[events_in % NUM_EVENTS].what = what;
	events[events_in % NUM_EVENTS].value = value;
	events_in++;
}
void lxr_button(uint8_t button, uint8_t isPressed)	{ event_put(button, (int8_t)isPressed); }
void lxr_encoder(uint8_t encoder, int8_t steps)		{ event_put(EVENT_ENCODER | encoder, steps); }

static void event_take(void)
{
	const uint8_t what = events[events_out % NUM_EVENTS].what;
	const int8_t value = events[events_out % NUM_EVENTS].value;
	events_out++;
	if(what & EVENT_ENCODER)
		fm1_encoder(what & 0x7F, value);
	else
		fm1_button(what, (uint8_t)value);
}

void lxr_events(void)
{
	if(isBusy)
		return;
	while(events_out != events_in)
	{
		busy_begin();
		event_take();
		busy_end();
		events_time = systick_ticks;
	}
}

static uint32_t sound_time;		//when something was heard last
int lxr_isPlaying(void)	{ return seq_isRunning(); }
void lxr_save(void)
{
	if(isBusy)
		return;
	const uint8_t isPlaying = seq_isRunning();
	//the LXR's autosave. While the sequencer runs only as long as nothing has to be erased for it
	if(!isPlaying || flashdisk_numErased() >= 6)
	{
		busy_begin();
		preset_processTimer();
		busy_end();
	}
	//erasing interrupts the sound: when it is silent
	const uint32_t now = systick_ticks;
	if(!isPlaying && now - sound_time > 2 * TICKS_PER_SECOND && now - events_time > 2 * TICKS_PER_SECOND && flashdisk_flash(0))
		flashdisk_tidy();
}

static volatile uint32_t lights[2];
uint64_t lxr_lights(void)	{ return (uint64_t)lights[1] << 32 | lights[0]; }
static volatile uint8_t screen_isNew;
int lxr_screenIsNew(void)	{ return screen_isNew; }
void lxr_screenDone(void)	{ screen_isNew = 0; }
uint32_t fm1_loadGaps, voices_waitTicks;
void lxr_addLoad(uint32_t ticks)
{
	//without the time it waited for the second core (four blocks at once: APP_BLOCK)
	fm1_loadAdd(FM1_LOAD_CORE_1, ticks - voices_waitTicks / 4);
	voices_waitTicks = 0;
}
void lxr_setLoad(uint32_t numUnderruns)
{
	error = (int)numUnderruns;
	fm1_loadGaps = numUnderruns;
	fm1_loadShow(fm1_menuLoadPage());
}

uint32_t lxr_brightness(void)	{ return activeParameters[PAR_FM1_DISPLAY] | (uint32_t)activeParameters[PAR_FM1_BUTTONS] << 8; }
void lxr_setBrightness(uint8_t display, uint8_t buttons)
{
	activeParameters[PAR_FM1_DISPLAY] = display;
	activeParameters[PAR_FM1_BUTTONS] = buttons;
}

//----------------------------------------------------------------------- main loop
void lxr_init(uint32_t seed)
{
	rng_state = seed | 1;
	htim2.Instance = TIM2;
	huart3.Instance = USART3;
	hsd1.State = HAL_SD_STATE_READY;
	//cables in both sockets of stereo output 1: the FM-1 has one stereo output, everything plays there
	switch_l1_GPIO_Port->IDR |= switch_l1_Pin;
	switch_r1_GPIO_Port->IDR |= switch_r1_Pin;
	//the FM-1 has no faders: full volume
	for(int i=0;i<6;i++)
		adc_faderValues[i] = 1.f;

	menu_init();
	lxr_setBrightness(16, 15);
	soundengine_init();
	const uint8_t hasFiles = card_start() == FR_OK;
	if(!hasFiles)
	{
		preset_createProject(0);
		preset_loadDefaultGlobals();
		menu_sendAllGlobals();
		morphParameters = mainParameters[0];
	}
	initMidiUart();
	buttonHandler_init();
	if(hasFiles)
	{
		preset_initTmpFolder();
		loadTmpFolderFiles();
		preset_LoadTmpKit();
		preset_LoadTmpPat();
	}
	isBackground = 0;
	led_updateSeqLeds();
	preset_resetAllSaveTimers();
#if CPU_METER
	cpuMeter_resetPeaks();
#endif
	lcd_process_display_interrupt = 1;
	menu_repaintAll();
}

static void mainLoop(void)
{
	if(mikado_process())
		led_updateSeqLeds();
	soundengine_process();
	buttonHandler_tick();
	menu_parseEncoder(0, fm1_isPushed());
	if(lcd_process_display_interrupt)
		menu_uiTick();
	led_tickHandler();
	uart_processMidi();
	//(preset_processTimer(): lxr_save())
}

//what the LXR's audio interrupt does
static void backgroundLoop(void)
{
	seq_tick();
	soundengine_calcNextSampleBlock();
	uart_processMidi();
}

static void renderBlock(int32_t* lr, const uint32_t gain)
{
	static uint32_t ticks;
	static uint8_t half;
	const uint8_t mode = audioMode;
	if(mode == AUDIO_SILENT)
	{
		for(ticks += OUTPUT_DMA_SIZE * TICKS_PER_SECOND;ticks >= SAMPLE_RATE;ticks -= SAMPLE_RATE)
			systick_ticks++;
		memset(lr, 0, OUTPUT_DMA_SIZE * 2 * sizeof(*lr));
		return;
	}
	void (*const loop)(void) = mode == AUDIO_ALL ? mainLoop : backgroundLoop;
	half ^= 1;
	bCurrentSampleValid = half;
#if CPU_METER
	cpuMeter_blockRequested();
#endif
	for(ticks += OUTPUT_DMA_SIZE * TICKS_PER_SECOND;ticks >= SAMPLE_RATE;ticks -= SAMPLE_RATE)
	{
		systick_ticks++;
		if(lcd_process_display_interrupt && mode == AUDIO_ALL)
			for(int i=0;i<4;i++)
				menu_tick();
		loop();
	}
	while(bCurrentSampleValid != SAMPLE_VALID)
		loop();
	const int16_t* const out = &dma_buffer2[half * OUTPUT_DMA_SIZE * 2];
	//16 bit x gain 0..4096 -> 24 bit
	uint32_t isHeard = 0;
	for(int i=0;i<OUTPUT_DMA_SIZE*2;i++)
	{
		isHeard |= (uint32_t)(out[i] + 8) > 16u;
		lr[i] = (out[i] * (int32_t)gain) >> 4;
	}
	if(isHeard)
		sound_time = systick_ticks;
}

void lxr_render(int32_t* lr, uint32_t n, uint32_t gain_q12)
{
	isRendering = 1;
	for(uint32_t i=0;i<n;i+=OUTPUT_DMA_SIZE)
	{
		render_frame = i;
		renderBlock(&lr[2*i], gain_q12);
	}

	uint32_t now[2] = { 0, 0 };
	for(uint8_t i=0;i<FM1_NUM_BUTTONS;i++)
		if(fm1_isLit(i))
			now[i >> 5] |= 1u << (i & 31);
	lights[0] = now[0];
	lights[1] = now[1];
	fm1_brightness = activeParameters[PAR_FM1_DISPLAY];
	if(!screen_isNew && fm1_screenTake())
		screen_isNew = 1;
	lxr_renderCount++;
	isRendering = 0;
}
