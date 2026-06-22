// Copyright (c) Kuba Szczodrzyński 2026-6-21.

#include "piconerd.h"

#include <spiutil.h>

enum {
	SPI_RDSR   = 0x05,
	SPI_RDID   = 0x9F,
	SPI_READ   = 0x03,
	SPI_RDSFDP = 0x5A,
};

typedef struct __attribute__((packed)) cfg_t {
	uint32_t freq;
	uint8_t sck_pin;
	uint8_t mosi_pin;
	uint8_t miso_pin;
	uint8_t cs_pin;
	uint32_t page_bytes;
	uint32_t sector_bytes;
	uint32_t block_bytes;
	uint32_t flash_bytes;
} cfg_t;

typedef struct data_t {
	spiu_t *spiu;

	uint8_t rdid[4];
	uint8_t sfdp[128];
} data_t;

static pn_err_t get_info(pn_info_t info, bool cached, void *buf, uint32_t *len);
static cfg_t cfg   = {};
static data_t data = {};

static pn_err_t load(const void *config, uint32_t len) {
	if (len > sizeof(cfg_t))
		return PN_ERR_BAD_CONFIG;
	memcpy(&cfg, config, len);

	uint8_t sck	 = cfg.sck_pin;
	uint8_t mosi = cfg.mosi_pin;
	uint8_t miso = cfg.miso_pin;
	uint8_t cs	 = cfg.cs_pin;
	LT_D("SPI configuration: SCK=%u, MOSI=%u, MISO=%u, CS=%u, freq=%lu", sck, mosi, miso, cs, cfg.freq);
	spiu_free(data.spiu);
	data.spiu = spiu_init(sck, mosi, miso, cs, cfg.freq, /* soft_cs= */ true);
	if (data.spiu == NULL) {
		LT_W("Invalid GPIO configuration");
		return PN_ERR_BAD_GPIO;
	}

	uint32_t info_len = sizeof(data.rdid);
	get_info(PN_INFO_SPI_NOR_RDID, false, data.rdid, &info_len);
	info_len = sizeof(data.sfdp);
	get_info(PN_INFO_SPI_NOR_SFDP, false, data.sfdp, &info_len);

	if (data.rdid[0] == data.rdid[1] && data.rdid[1] == data.rdid[2])
		return PN_ERR_FAILED;

	if (cfg.page_bytes == 0)
		cfg.page_bytes = 256;
	if (cfg.sector_bytes == 0)
		cfg.sector_bytes = 4096;
	if (cfg.block_bytes == 0)
		cfg.block_bytes = 64 * 1024;
	if (cfg.flash_bytes == 0)
		cfg.flash_bytes = 1 << data.rdid[2];

	LT_I("Detected flash chip: %02x %02x %02x (%lu bytes)", data.rdid[0], data.rdid[1], data.rdid[2], cfg.flash_bytes);

	return PN_ERR_OK;
}

static void unload() {
	spiu_free(data.spiu);
	data.spiu = NULL;
}

static pn_err_t get_name(uint8_t vendor_id[8], uint8_t product_id[16], uint8_t product_rev[4]) {
	strncpy((char *)vendor_id, "SPI-SD", 8);
	snprintf((char *)product_id, 16, "%02X %02X %02X", data.rdid[0], data.rdid[1], data.rdid[2]);
	strncpy((char *)product_rev, "0.0", 4);
	return PN_ERR_OK;
}

static pn_err_t get_capacity(uint32_t *block_count, uint16_t *block_size) {
	*block_count = cfg.flash_bytes / cfg.sector_bytes;
	*block_size	 = cfg.sector_bytes;
	return PN_ERR_OK;
}

static pn_err_t get_info(pn_info_t info, bool cached, void *buf, uint32_t *len) {
	uint8_t cmd[8] = {0};
	switch (info) {
		case PN_INFO_SPI_NOR_STATUS:
			*len   = 1;
			cmd[0] = SPI_RDSR;
			spiu_write_read(
				data.spiu,
				/* w_data= */ cmd,
				/* w_len= */ 1,
				/* r_data= */ buf,
				/* r_len= */ *len,
				/* dma= */ false
			);
			break;

		case PN_INFO_SPI_NOR_RDID:
			*len   = 4;
			cmd[0] = SPI_RDID;
			spiu_write_read(
				data.spiu,
				/* w_data= */ cmd,
				/* w_len= */ 1,
				/* r_data= */ buf,
				/* r_len= */ *len,
				/* dma= */ false
			);
			break;

		case PN_INFO_SPI_NOR_SFDP:
			*len   = 128;
			cmd[0] = SPI_RDSFDP;
			spiu_write_read(
				data.spiu,
				/* w_data= */ cmd,
				/* w_len= */ 5,
				/* r_data= */ buf,
				/* r_len= */ *len,
				/* dma= */ false
			);
			break;

		default:
			return PN_ERR_UNSUPPORTED;
	}

	return PN_ERR_OK;
}

static pn_err_t read(uint32_t block, uint32_t offset, void *buf, uint32_t len) {
	uint32_t addr  = block * cfg.sector_bytes + offset;
	uint8_t cmd[4] = {
		SPI_READ,
		(addr >> 16) & 0xFF,
		(addr >> 8) & 0xFF,
		(addr >> 0) & 0xFF,
	};
	spiu_write_read(data.spiu, /* w_data= */ cmd, /* w_len= */ 4, /* r_data= */ buf, /* r_len= */ len, /* dma= */ true);
	return PN_ERR_OK;
}

static pn_err_t write(uint32_t block, uint32_t offset, void *buf, uint32_t len) {
	return PN_ERR_UNSUPPORTED;
}

pn_mode_t mode_spi_nor = {
	.name			  = "SPI-NOR",
	.config			  = &cfg,
	.config_len		  = sizeof(cfg),
	.ops.load		  = load,
	.ops.unload		  = unload,
	.ops.get_name	  = get_name,
	.ops.get_capacity = get_capacity,
	.ops.get_info	  = get_info,
	.ops.read		  = read,
	.ops.write		  = write,
};
