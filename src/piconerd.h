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

#include "piconerd_ctrl.h"
#include "piconerd_macros.h"
#include "piconerd_types.h"

typedef struct piconerd_t {
	pn_mode_t *modes;
	pn_mode_t *mode;
	bool write_enable;
	bool allow_mount;
} piconerd_t;

// piconerd.c
extern piconerd_t pn;
pn_err_t pn_mode_config(uint8_t index, void *config, uint32_t len);
pn_err_t pn_mode_benchmark(pn_packet_t *pkt);

// piconerd_ctrl.c
pn_err_t pn_cmd_check_hdr(const pn_packet_t *pkt);
pn_err_t pn_cmd_handle(pn_packet_t *pkt);

// utils.c
void hexdump(const uint8_t *buf, size_t len);
void strncpy2(char *, const char *, size_t);
const char *pn_error_str(pn_err_t err);
