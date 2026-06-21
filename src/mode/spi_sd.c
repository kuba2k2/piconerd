// Copyright (c) Kuba Szczodrzyński 2026-6-21.

#include "piconerd.h"

#include <sd.h>

typedef struct __attribute__((packed)) cfg_t {
	uint32_t freq;
	uint8_t sck_pin;
	uint8_t mosi_pin;
	uint8_t miso_pin;
	uint8_t cs_pin;
	bool use_dma;
} cfg_t;

static cfg_t cfg = {};
static sd_t sd	 = {};

static pn_err_t load(const void *config, uint32_t len) {
	if (len > sizeof(cfg_t))
		return PN_ERR_BAD_CONFIG;
	memcpy(&cfg, config, len);

	uint8_t sck	 = cfg.sck_pin;
	uint8_t mosi = cfg.mosi_pin;
	uint8_t miso = cfg.miso_pin;
	uint8_t cs	 = cfg.cs_pin;
	LT_D(
		"SPI configuration: freq=%lu, SCK=%u, MOSI=%u, MISO=%u, CS=%u, DMA=%s",
		cfg.freq,
		sck,
		mosi,
		miso,
		cs,
		cfg.use_dma ? "true" : "false"
	);

	if ((sck == 2 || sck == 6 || sck == 18) && (mosi == 3 || mosi == 7 || mosi == 19) &&
		(miso == 4 || miso == 16 || miso == 20) && (cs == 5 || cs == 17 || cs == 21)) {
		LT_D("Using SPI0");
		sd.spi.inst = spi0;
	} else if ((sck == 10 || sck == 14 || sck == 26) && (mosi == 11 || mosi == 15 || mosi == 27) &&
			   (miso == 8 || miso == 12 || miso == 28) && (cs == 9 || cs == 13)) {
		LT_D("Using SPI1");
		sd.spi.inst = spi1;
	} else {
		LT_W("Invalid GPIO configuration");
		return PN_ERR_BAD_GPIO;
	}

	sd.spi.sck_pin = sck;
	sd.spi.tx_pin  = mosi;
	sd.spi.rx_pin  = miso;
	sd.spi.cs_pin  = cs;
	sd.spi.use_dma = cfg.use_dma;
	sd_spi_init(&sd, cfg.freq);

	LT_I("Initializing SD card...");
	sd_err_t err = sd_init(&sd);
	if (err != SD_ERR_OK) {
		LT_E("SD init failed; err=%s", sd_error_str(err));
		return PN_ERR_FAILED;
	}
	LT_I("Detected SD card '%s', %lu MiB", sd.name, sd.sectors / 2048);

	return PN_ERR_OK;
}

static void unload() {
	sd_spi_deinit(&sd);
}

static pn_err_t get_name(uint8_t vendor_id[8], uint8_t product_id[16], uint8_t product_rev[4]) {
	if (!sd.init_ok)
		return PN_ERR_UNINITIALIZED;
	strncpy((char *)vendor_id, "SPI-SD", 8);
	strncpy((char *)product_id, sd.name, 16);
	product_rev[0] = '0' + (sd.cid[8] >> 4);
	product_rev[1] = '.';
	product_rev[2] = '0' + (sd.cid[8] & 0xF);
	product_rev[3] = '\0';
	return PN_ERR_UNSUPPORTED;
}

static pn_err_t get_capacity(uint32_t *block_count, uint16_t *block_size) {
	if (!sd.init_ok)
		return PN_ERR_UNINITIALIZED;
	*block_count = sd.sectors;
	*block_size	 = 512;
	return PN_ERR_OK;
}

static pn_err_t get_info(pn_info_t info, bool cached, void *buf, uint32_t *len) {
	if (!sd.init_ok)
		return PN_ERR_UNINITIALIZED;

	sd_err_t err = SD_ERR_OK;
	switch (info) {
		case PN_INFO_SPI_SD_CSD:
			*len = tu_min16(*len, sizeof(sd.csd));
			if (cached)
				memcpy(buf, sd.csd, *len);
			else
				err = sd_csd(&sd, buf, *len);
			break;

		case PN_INFO_SPI_SD_CID:
			*len = tu_min16(*len, sizeof(sd.cid));
			if (cached)
				memcpy(buf, sd.cid, *len);
			else
				err = sd_cid(&sd, buf, *len);
			break;

		default:
			return PN_ERR_UNSUPPORTED;
	}

	if (err == SD_ERR_OK)
		return PN_ERR_OK;
	LT_E("SD info failed; err=%s", sd_error_str(err));
	return PN_ERR_FAILED;
}

static pn_err_t read(uint32_t block, uint32_t offset, void *buf, uint32_t len) {
	if (!sd.init_ok)
		return PN_ERR_UNINITIALIZED;
	if (offset % 512 || len % 512)
		return PN_ERR_UNSUPPORTED;

	sd_err_t err = sd_read(&sd, /* data= */ buf, /* start= */ block + offset / 512, /* count= */ len / 512);
	if (err == SD_ERR_OK)
		return PN_ERR_OK;
	LT_E("SD read failed; err=%s", sd_error_str(err));
	return PN_ERR_FAILED;
}

static pn_err_t write(uint32_t block, uint32_t offset, void *buf, uint32_t len) {
	if (!sd.init_ok)
		return PN_ERR_UNINITIALIZED;
	if (offset % 512 || len % 512)
		return PN_ERR_UNSUPPORTED;

	sd_err_t err = sd_write(&sd, /* data= */ buf, /* start= */ block + offset / 512, /* count= */ len / 512);
	if (err == SD_ERR_OK)
		return PN_ERR_OK;
	LT_E("SD write failed; err=%s", sd_error_str(err));
	return PN_ERR_FAILED;
}

pn_mode_t mode_spi_sd = {
	.name			  = "SPI-SD",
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
