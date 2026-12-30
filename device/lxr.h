/*
 * The LXR for the FM-1's app (app.c): everything in here may be called while the audio interrupt runs the LXR.
 *
 * Copyright (C) 2026 OLXR2+boris contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */
#ifndef LXR_H
#define LXR_H
#include <stdint.h>

/* before the audio starts */
void lxr_init(uint32_t seed);
/* audio interrupt: the whole LXR (sequencer, menu, sound) for n frames, n a multiple of 64 */
void lxr_render(int32_t* lr, uint32_t n, uint32_t gain_q12);
void lxr_midiIn(uint32_t status, uint32_t data1, uint32_t data2);
/* main loop: what the player does. FM1_... of src/fm1.h */
void lxr_button(uint8_t button, uint8_t isPressed);
void lxr_encoder(uint8_t encoder, int8_t steps);
/* main loop: gives that to the LXR, and saves what has changed. It may take seconds (a project) and calls app_pump() */
void lxr_events(void);
void lxr_save(void);
/* main loop: a request of the web page for the projects (src/fm1_files.h), packed. out: FILES_PACKED bytes. Returns the size of the
 * answer, 0: none */
uint32_t lxr_files(const uint8_t *in, uint32_t size, uint8_t *out);
/* 1: the sequencer runs */
int lxr_isPlaying(void);
/* how often the audio interrupt has run */
extern volatile uint32_t lxr_renderCount;
/* bit n: button or key n of enum Fm1Button is lit */
uint64_t lxr_lights(void);
/* 1: there is a new picture. Draw it with fm1_screenDraw(), then call lxr_screenDone() */
int lxr_screenIsNew(void);
void lxr_screenDone(void);
/* once a second: how often the sound was late since the start */
void lxr_setLoad(uint32_t numUnderruns);
/* config menu: display, buttons << 8, both 1..16. Set it before the audio starts */
uint32_t lxr_brightness(void);
void lxr_setBrightness(uint8_t display, uint8_t buttons);
/* how long a block of 64 took, all of it, in ticks of 24 MHz */
void lxr_addLoad(uint32_t ticks);

/* given by app.c */
uint32_t app_lock(void);			/* keeps the audio interrupt out */
void app_unlock(uint32_t was);
void app_pump(void);				/* while the LXR is busy in the main loop: display, watchdog */
uint32_t app_ticks24(void);			/* 24 MHz */
uint32_t app_core(void);			/* 0 or 1: the core that runs the caller */
/* the second core: hands it job(arg), 0: it takes none. Then waits for it, 0: it has not done it */
int app_core2Run(void (*job)(uint32_t), uint32_t arg);
int app_core2Wait(void);
void app_midiOut(uint32_t status, uint32_t data1, uint32_t data2);
/* USB audio, during lxr_render(): what the computer plays for this block (L R, 24 bits) or 0, whether it records, and n frames of
 * 8 channels for it */
const int32_t *app_usbIn(void);
int app_usbIsRecording(void);
void app_usbSend(const int32_t *frames, uint32_t n);
/* the files as a drive of the computer. MIDI and audio over USB are off meanwhile; poll it all the time.
 * buffer: of 512 bytes, aligned to 4, 0 ends it */
enum { APP_DISK_WAITING, APP_DISK_CONNECTED, APP_DISK_EJECTED };
void app_disk(uint8_t *buffer);
int app_diskPoll(void);
int app_diskIsBusy(void);
#endif
