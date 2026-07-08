// Copyright (c) Kuba Szczodrzyński 2026-6-19.

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <bsp/board.h>
#include <hardware/clocks.h>
#include <hardware/pio.h>
#include <pico/bootrom.h>
#include <pico/stdlib.h>
#include <pico/usb_reset_interface.h>
#include <tusb.h>

#include <lt_logger.h>
#include <tusb_config.h>
#include <utlist.h>

#include "piconerd_enum.h"
#include "piconerd_mode.h"

typedef struct piconerd_t {
	pn_mode_t *modes;
	pn_mode_t *mode;
	bool write_enable;
	bool allow_mount;
} piconerd_t;

// piconerd.c
extern piconerd_t pn;
pn_err_t pn_mode_config(uint8_t index, void *config, uint32_t len);

// utils.c
void hexdump(const uint8_t *buf, size_t len);
const char *pn_error_str(pn_err_t err);
