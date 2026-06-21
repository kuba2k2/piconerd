// Copyright (c) Kuba Szczodrzyński 2026-6-19.

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <bsp/board.h>
#include <hardware/clocks.h>
#include <hardware/dma.h>
#include <hardware/pio.h>
#include <hardware/spi.h>
#include <pico/bootrom.h>
#include <pico/stdlib.h>
#include <pico/usb_reset_interface.h>
#include <tusb.h>

#include <lt_logger.h>
#include <tusb_config.h>
#include <utlist.h>

#include "piconerd_enum.h"

typedef struct pn_mode_t {
	uint8_t index;
	const char *name;

	void *config;
	uint32_t config_len;

	struct {
		pn_err_t (*load)(const void *config, uint32_t len);
		void (*unload)();

		pn_err_t (*get_name)(uint8_t vendor_id[8], uint8_t product_id[16], uint8_t product_rev[4]);
		pn_err_t (*get_capacity)(uint32_t *block_count, uint16_t *block_size);
		pn_err_t (*get_info)(pn_info_t info, bool cached, void *buf, uint32_t *len);

		pn_err_t (*read)(uint32_t block, uint32_t offset, void *buf, uint32_t len);
		pn_err_t (*write)(uint32_t block, uint32_t offset, void *buf, uint32_t len);
	} ops;

	struct pn_mode_t *next;
} pn_mode_t;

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
spi_inst_t *spi_get_inst(uint sck, uint tx, uint rx, uint cs);
