/*
 * OLXR2+boris as an app of fm1-base: its settings and the functions that the platform calls.
 *
 * Copyright (C) 2026 OLXR2+boris contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "OLXR2+BORIS"
#define APP_SPLASH_RGB RGB(255, 42, 28)
#define APP_BLOCK 256u					/* four blocks of the LXR */
#define APP_CANVAS_PX (240u * 24u)		/* the display is drawn in ten strips */

#define APP_DIM_LEVELS
#define APP_SPLASH
#define APP_USB_CAPTURE					/* 8 channels to the computer: app_usb_capture() */
#define APP_USB_ROUTE					/* what the computer plays goes through the LXR's mixer */

/* the platform's calibration of the panel, and the brightness, which is not a part of the projects. The LXR's files are in
 * flashdisk.c, from FLASHDISK_START on, below both */
#define FLASHDISK_START 0x97000u
enum { OBJ_PANEL, OBJ_LIGHT, OBJ_NOBJ };
#define APP_STORE_MAP {0xDC000u, 0xDA000u}

/* the web page's requests for the projects */
#define APP_SYSEX
int app_sysex(const uint8_t *p, uint32_t n);

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
const int32_t *app_usb_capture(const int32_t *lr, uint32_t n);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_splash(void);
void app_say(const char *a, const char *b);

#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
