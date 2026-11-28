// Copyright (c) Kuba Szczodrzyński 2026-11-27.

#include "piconerd.h"

#include <nandc.h>

typedef struct __attribute__((packed)) cfg_t {
	uint32_t freq;
	bool with_oob;
	bool use_cache;
	uint16_t : 16;
	uint32_t page_bytes;
	uint32_t page_oob;
	uint32_t block_pages;
	uint32_t total_blocks;
} cfg_t;

typedef struct data_t {
	nandc_t nc;

	uint8_t id[NANDC_ID_LEN];
	uint16_t : 16;
	uint8_t onfi[NANDC_PARAM_LEN];
} data_t;

static cfg_t cfg		  = {};
static data_t data		  = {};
static pn_device_t device = {};

static pn_err_t load(const void *config, uint32_t len) {
	if (len > sizeof(cfg_t))
		return PN_ERR_BAD_CONFIG;
	memcpy(&cfg, config, len);

	bool has_config	 = cfg.page_bytes || cfg.page_oob || cfg.block_pages || cfg.total_blocks;
	bool full_config = cfg.page_bytes && cfg.page_oob && cfg.block_pages && cfg.total_blocks;
	if (has_config && !full_config)
		return PN_ERR_BAD_CONFIG;

	data.nc.pio	   = pio1;
	data.nc.sm	   = 1;
	data.nc.clkdiv = (float)clock_get_hz(clk_sys) / (float)cfg.freq;
	LT_D("NAND configuration: freq=%lu, clkdiv=%f", cfg.freq, data.nc.clkdiv);
	nandc_init(&data.nc);

	LT_I("Initializing NAND...");
	nandc_reset(&data.nc);
	sleep_ms(10);

	nandc_read_id(&data.nc, data.id);
	if (data.id[0] == data.id[1] && data.id[1] == data.id[2] && data.id[2] == data.id[3])
		return PN_ERR_FAILED;

	LT_I("Detected NAND chip: %02x %02x %02x %02x %02x", data.id[0], data.id[1], data.id[2], data.id[3], data.id[4]);

	nandc_read_param(&data.nc, data.onfi);
	bool has_onfi = memcmp(data.onfi, "ONFI", 4) == 0;

	if (!has_config) {
		if (!has_onfi)
			// no ONFI parameters, so page sizes have to be specified
			return PN_ERR_CONFIG_REQUIRED;

		const uint16_t *onfi16 = (void *)data.onfi;
		const uint32_t *onfi32 = (void *)data.onfi;

		cfg.page_bytes	 = onfi32[80 / sizeof(uint32_t)];
		cfg.page_oob	 = onfi16[84 / sizeof(uint16_t)];
		cfg.block_pages	 = onfi32[92 / sizeof(uint32_t)];
		cfg.total_blocks = onfi32[96 / sizeof(uint32_t)];
	}

	uint64_t total_size = (uint64_t)cfg.page_bytes * cfg.block_pages * cfg.total_blocks;
	LT_I(
		"Page size: %lu+%lu, block size: %lu pages, total size: %lu blocks (%llu bytes, excl. OOB)",
		cfg.page_bytes,
		cfg.page_oob,
		cfg.block_pages,
		cfg.total_blocks,
		total_size
	);

	memset(&device, 0, sizeof(device));
	device.block_count = cfg.total_blocks * cfg.block_pages;
	device.block_size  = cfg.with_oob ? cfg.page_bytes + cfg.page_oob : cfg.page_bytes;
	device.read_bytes  = device.block_size;
	device.write_bytes = device.block_size;
	device.erase_bytes = device.block_size * cfg.block_pages;
	if (has_onfi) {
		memcpy(device.vendor, &data.onfi[32], 12);
		memcpy(device.product, &data.onfi[44], 20);
		// strip trailing whitespace
		char *s = &device.vendor[11];
		while (*s == ' ') {
			*s-- = '\0';
		}
		s = &device.product[19];
		while (*s == ' ') {
			*s-- = '\0';
		}
	} else {
		strcpy(device.vendor, "NAND");
		sprintf(device.product, "%02x %02x %02x %02x %02x", data.id[0], data.id[1], data.id[2], data.id[3], data.id[4]);
	}

	return PN_ERR_OK;
}

static void unload() {
	nandc_deinit(&data.nc);
}

static pn_err_t get_info(pn_info_t info, bool cached, void *buf, uint32_t *len) {
	switch (info) {
		case PN_INFO_NAND_STATUS:
			*len			= 1;
			*(uint8_t *)buf = nandc_status(&data.nc);
			break;
		case PN_INFO_NAND_ID:
			*len = pn_min(*len, NANDC_ID_LEN);
			nandc_read_id(&data.nc, buf);
			break;
		case PN_INFO_NAND_ID_ONFI:
			*len = pn_min(*len, NANDC_ID_ONFI_LEN);
			nandc_read_id_onfi(&data.nc, buf);
			break;
		case PN_INFO_NAND_PARAM:
			*len = pn_min(*len, NANDC_PARAM_LEN);
			nandc_read_param(&data.nc, buf);
			break;
		case PN_INFO_NAND_UNIQID:
			*len = pn_min(*len, NANDC_UNIQID_LEN);
			nandc_read_uniqid(&data.nc, buf);
			break;
		default:
			return PN_ERR_UNSUPPORTED;
	}
	return PN_ERR_OK;
}

static pn_err_t read(uint64_t addr, void *buf, uint32_t len) {
	if (addr % device.block_size || len % device.block_size)
		return PN_ERR_UNSUPPORTED;

	uint32_t page = addr / device.block_size;
	uint8_t *buf8 = buf;
	while (len >= device.block_size) {
		nandc_read_page(&data.nc, page, buf8, device.block_size, /* cache= */ false);
		page += 1;
		buf8 += device.block_size;
		len -= device.block_size;
	}

	return PN_ERR_OK;
}

static pn_err_t write(uint64_t addr, void *buf, uint32_t len) {
	if (addr % device.block_size || len % device.block_size)
		return PN_ERR_UNSUPPORTED;

	uint32_t page = addr / device.block_size;
	uint8_t *buf8 = buf;
	while (len >= device.block_size) {
		nandc_page_program(&data.nc, page, buf8, device.block_size);
		page += 1;
		buf8 += device.block_size;
		len -= device.block_size;
	}

	return PN_ERR_OK;
}

pn_mode_t mode_nand = {
	.name		  = "NAND",
	.config		  = &cfg,
	.config_len	  = sizeof(cfg),
	.ops.load	  = load,
	.ops.unload	  = unload,
	.ops.get_info = get_info,
	.ops.read	  = read,
	.ops.write	  = write,
	.device		  = &device,
};
