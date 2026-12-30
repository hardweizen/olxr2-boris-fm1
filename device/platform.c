/*
 * The LXR's hardware on the FM-1: takes the place of its main.c, interrupts and drivers, like web/platform.c in the
 * browser. The whole LXR runs in the FM-1's audio interrupt, one block of 64 frames after the other, so that menu,
 * sequencer and sound never interrupt each other, as on the LXR. The main loop only reads the panel and draws.
 *
 * No card in this version: the LXR finds none, and starts with an empty project.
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
#include "Soundengine/CpuMeter.h"
#include "IO/adcPots.h"
#include "fm1.h"
#include "lxr.h"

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
	static DWT_Type dwt;
	*(volatile uint32_t*)&dwt.CYCCNT = app_ticks24() * 9;	//24 -> 216 MHz
	return &dwt;
}
uint32_t HAL_GetTick(void)			{ return systick_ticks / (TICKS_PER_SECOND / 1000); }
void HAL_Delay(uint32_t ms)			{ (void)ms; }	//waits only show messages
uint32_t HAL_RCC_GetHCLKFreq(void)	{ return SystemCoreClock; }
HAL_StatusTypeDef HAL_TIM_Base_Start_IT(TIM_HandleTypeDef* t)	{ (void)t; return HAL_ERROR; }
HAL_StatusTypeDef HAL_TIM_Base_Stop_IT(TIM_HandleTypeDef* t)	{ (void)t; return HAL_OK; }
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

//only the dialog "SD card to USB?" asks directly and waits for a click: it gets one
uint8_t encode_readButton(void)
{
	static uint8_t button;
	return button ^= 1;
}
int8_t encode_read4(void)	{ return 0; }

//----------------------------------------------------------------------- no card
uint8_t BSP_SD_IsDetected(void)	{ return SD_NOT_PRESENT; }
static DSTATUS no_status(BYTE lun)	{ (void)lun; return STA_NOINIT | STA_NODISK; }
static DRESULT no_read(BYTE lun, BYTE* data, DWORD sector, UINT num)	{ (void)lun; (void)data; (void)sector; (void)num; return RES_NOTRDY; }
static DRESULT no_write(BYTE lun, const BYTE* data, DWORD sector, UINT num)	{ (void)lun; (void)data; (void)sector; (void)num; return RES_NOTRDY; }
static DRESULT no_ioctl(BYTE lun, BYTE command, void* data)	{ (void)lun; (void)command; (void)data; return RES_NOTRDY; }
const Diskio_drvTypeDef SD_Driver = { no_status, no_status, no_read, no_write, no_ioctl };
HAL_SD_CardStateTypeDef HAL_SD_GetCardState(SD_HandleTypeDef* h)	{ (void)h; return HAL_SD_CARD_ERROR; }
HAL_StatusTypeDef HAL_SD_Abort(SD_HandleTypeDef* h)	{ (void)h; return HAL_OK; }
HAL_StatusTypeDef HAL_SD_ReadBlocks_DMA(SD_HandleTypeDef* h, uint8_t* data, uint32_t block, uint32_t num)
{
	(void)h; (void)data; (void)block; (void)num;
	return HAL_ERROR;
}

//----------------------------------------------------------------------- USB: MIDI only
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

//----------------------------------------------------------------------- panel: from the main loop to the audio interrupt
#define NUM_EVENTS 64		//a power of 2
static volatile struct { uint8_t what; int8_t value; } events[NUM_EVENTS];
static volatile uint32_t events_in, events_out;
#define EVENT_ENCODER 0x80

static void event_put(const uint8_t what, const int8_t value)
{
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
	if(events_out == events_in)
		return;
	const uint8_t what = events[events_out % NUM_EVENTS].what;
	const int8_t value = events[events_out % NUM_EVENTS].value;
	events_out++;
	if(what & EVENT_ENCODER)
		fm1_encoder(what & 0x7F, value);
	else
		fm1_button(what, (uint8_t)value);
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
void lxr_setLoad(uint32_t percent, uint32_t numUnderruns)
{
	fm1_shownLoad = (uint8_t)(percent < 1 ? 1 : percent > 255 ? 255 : percent);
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
	hsd1.State = HAL_SD_STATE_RESET;
	//cables in both sockets of stereo output 1: the FM-1 has one stereo output, everything plays there
	switch_l1_GPIO_Port->IDR |= switch_l1_Pin;
	switch_r1_GPIO_Port->IDR |= switch_r1_Pin;
	//the FM-1 has no faders: full volume
	for(int i=0;i<6;i++)
		adc_faderValues[i] = 1.f;

	menu_init();
	MX_FATFS_Init();
	soundengine_init();
	preset_createProject(0);
	preset_loadDefaultGlobals();
	menu_sendAllGlobals();
	morphParameters = mainParameters[0];
	initMidiUart();
	buttonHandler_init();
	led_updateSeqLeds();
	preset_resetAllSaveTimers();
#if CPU_METER
	cpuMeter_resetPeaks();
#endif
	lxr_setBrightness(16, 15);
	lcd_process_display_interrupt = 1;
	menu_repaintAll();
}

static void mainLoop(void)
{
	if(mikado_process())
		led_updateSeqLeds();
	soundengine_process();
	event_take();
	buttonHandler_tick();
	menu_parseEncoder(0, fm1_isPushed());
	if(lcd_process_display_interrupt)
		menu_uiTick();
	led_tickHandler();
	uart_processMidi();
	//(no preset_processTimer(): there is nothing to save to)
}

static void renderBlock(int32_t* lr, const uint32_t gain)
{
	static uint32_t ticks;
	static uint8_t half;
	half ^= 1;
	bCurrentSampleValid = half;
#if CPU_METER
	cpuMeter_blockRequested();
#endif
	for(ticks += OUTPUT_DMA_SIZE * TICKS_PER_SECOND;ticks >= SAMPLE_RATE;ticks -= SAMPLE_RATE)
	{
		systick_ticks++;
		if(lcd_process_display_interrupt)
			for(int i=0;i<4;i++)
				menu_tick();
		mainLoop();
	}
	while(bCurrentSampleValid != SAMPLE_VALID)
		mainLoop();
	const int16_t* const out = &dma_buffer2[half * OUTPUT_DMA_SIZE * 2];
	//16 bit x gain 0..4096 -> 24 bit
	for(int i=0;i<OUTPUT_DMA_SIZE*2;i++)
		lr[i] = (out[i] * (int32_t)gain) >> 4;
}

void lxr_render(int32_t* lr, uint32_t n, uint32_t gain_q12)
{
	for(uint32_t i=0;i<n;i+=OUTPUT_DMA_SIZE)
		renderBlock(&lr[2*i], gain_q12);

	uint32_t now[2] = { 0, 0 };
	for(uint8_t i=0;i<FM1_NUM_BUTTONS;i++)
		if(fm1_isLit(i))
			now[i >> 5] |= 1u << (i & 31);
	lights[0] = now[0];
	lights[1] = now[1];
	if(!screen_isNew && fm1_screenTake())
		screen_isNew = 1;
}
