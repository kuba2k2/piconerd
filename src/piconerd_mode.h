// Copyright (c) Kuba Szczodrzyński 2026-7-8.

#pragma once

#include <stdbool.h>
#include <stdint.h>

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
