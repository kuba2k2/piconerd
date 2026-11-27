// Copyright (c) Kuba Szczodrzyński 2026-6-21.

#include "piconerd.h"

#include <sdlib.h>

typedef struct __attribute__((packed)) cfg_t {
	uint32_t freq;
	uint8_t sck_pin;
	uint8_t mosi_pin;
	uint8_t miso_pin;
	uint8_t cs_pin;
} cfg_t;

static cfg_t cfg		  = {};
static sdlib_t sd		  = {};
static pn_device_t device = {};

static pn_err_t load(const void *config, uint32_t len) {
	if (len > sizeof(cfg_t))
		return PN_ERR_BAD_CONFIG;
	memcpy(&cfg, config, len);

	uint8_t sck	 = cfg.sck_pin;
	uint8_t mosi = cfg.mosi_pin;
	uint8_t miso = cfg.miso_pin;
	uint8_t cs	 = cfg.cs_pin;
	LT_D("SPI configuration: SCK=%u, MOSI=%u, MISO=%u, CS=%u, freq=%lu", sck, mosi, miso, cs, cfg.freq);
	sdlib_spi_init(&sd, sck, mosi, miso, cs, cfg.freq);
	if (sd.spiu == NULL) {
		LT_W("Invalid GPIO configuration");
		return PN_ERR_BAD_GPIO;
	}

	LT_I("Initializing SD card...");
	sd_err_t err = sdlib_init(&sd);
	if (err != SD_ERR_OK) {
		LT_E("SD init failed; err=%s", sdlib_error_str(err));
		return PN_ERR_FAILED;
	}
	LT_I("Detected SD card '%s', %lu MiB", sd.name, sd.sectors / 2048);

	memset(&device, 0, sizeof(device));
	device.block_count = sd.sectors;
	device.block_size  = 512;
	device.read_bytes  = 512;
	device.write_bytes = 512;
	device.erase_bytes = 512;
	strcpy(device.vendor, "SD/MMC");
	sprintf(device.product, "%s %d.%d", sd.name, sd.cid[8] >> 4, sd.cid[8] & 0xF);

	return PN_ERR_OK;
}

static void unload() {
	sdlib_spi_deinit(&sd);
}

static pn_err_t get_info(pn_info_t info, bool cached, void *buf, uint32_t *len) {
	sd_err_t err = SD_ERR_OK;
	switch (info) {
		case PN_INFO_SPI_SD_CSD:
			*len = pn_min(*len, sizeof(sd.csd));
			if (cached)
				memcpy(buf, sd.csd, *len);
			else
				err = sdlib_csd(&sd, buf, *len);
			break;

		case PN_INFO_SPI_SD_CID:
			*len = pn_min(*len, sizeof(sd.cid));
			if (cached)
				memcpy(buf, sd.cid, *len);
			else
				err = sdlib_cid(&sd, buf, *len);
			break;

		default:
			return PN_ERR_UNSUPPORTED;
	}

	if (err == SD_ERR_OK)
		return PN_ERR_OK;

	LT_E("SD info failed; err=%s", sdlib_error_str(err));
	return PN_ERR_FAILED;
}

static pn_err_t read(uint64_t addr, void *buf, uint32_t len) {
	if (addr % 512 || len % 512)
		return PN_ERR_UNSUPPORTED;

	sd_err_t err = sdlib_read(&sd, /* data= */ buf, /* start= */ addr / 512, /* count= */ len / 512);
	if (err == SD_ERR_OK)
		return PN_ERR_OK;

	LT_E("SD read failed; err=%s", sdlib_error_str(err));
	return PN_ERR_FAILED;
}

static pn_err_t write(uint64_t addr, void *buf, uint32_t len) {
	if (addr % 512 || len % 512)
		return PN_ERR_UNSUPPORTED;

	sd_err_t err = sdlib_write(&sd, /* data= */ buf, /* start= */ addr / 512, /* count= */ len / 512);
	if (err == SD_ERR_OK)
		return PN_ERR_OK;

	LT_E("SD write failed; err=%s", sdlib_error_str(err));
	return PN_ERR_FAILED;
}

pn_mode_t mode_sd_mmc = {
	.name		  = "SD/MMC",
	.config		  = &cfg,
	.config_len	  = sizeof(cfg),
	.ops.load	  = load,
	.ops.unload	  = unload,
	.ops.get_info = get_info,
	.ops.read	  = read,
	.ops.write	  = write,
	.device		  = &device,
};
