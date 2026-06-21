// Copyright (c) Kuba Szczodrzyński 2026-6-21.

#include "piconerd.h"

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
	spi_inst_t *spi;
	uint tx_dma;
	uint rx_dma;
	dma_channel_config tx_config;
	dma_channel_config rx_config;
	bool dma_claimed;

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
	LT_D("SPI configuration: freq=%lu, SCK=%u, MOSI=%u, MISO=%u, CS=%u", cfg.freq, sck, mosi, miso, cs);

	data.spi = spi_get_inst(sck, mosi, miso, cs);
	if (data.spi == spi0)
		LT_D("Using SPI0");
	else if (data.spi == spi1)
		LT_D("Using SPI1");
	else {
		LT_W("Invalid GPIO configuration");
		return PN_ERR_BAD_GPIO;
	}

	spi_init(data.spi, cfg.freq);
	spi_set_format(data.spi, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
	gpio_set_function(cfg.sck_pin, GPIO_FUNC_SPI);
	gpio_set_function(cfg.mosi_pin, GPIO_FUNC_SPI);
	gpio_set_function(cfg.miso_pin, GPIO_FUNC_SPI);
	gpio_set_function(cfg.cs_pin, GPIO_FUNC_SIO);
	gpio_set_dir(cfg.cs_pin, true);
	gpio_put(cfg.cs_pin, 1);

	data.tx_dma		 = dma_claim_unused_channel(true);
	data.rx_dma		 = dma_claim_unused_channel(true);
	data.tx_config	 = dma_channel_get_default_config(data.tx_dma);
	data.rx_config	 = dma_channel_get_default_config(data.rx_dma);
	data.dma_claimed = true;

	channel_config_set_transfer_data_size(&data.tx_config, DMA_SIZE_8);
	channel_config_set_transfer_data_size(&data.rx_config, DMA_SIZE_8);
	channel_config_set_dreq(&data.tx_config, spi_get_dreq(data.spi, true));
	channel_config_set_dreq(&data.rx_config, spi_get_dreq(data.spi, false));
	channel_config_set_sniff_enable(&data.tx_config, true);
	channel_config_set_sniff_enable(&data.rx_config, true);
	channel_config_set_write_increment(&data.tx_config, false);
	channel_config_set_read_increment(&data.rx_config, false);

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
	if (data.spi) {
		spi_deinit(data.spi);
		data.spi = NULL;
	}

	if (gpio_get_function(cfg.sck_pin) == GPIO_FUNC_SPI)
		gpio_set_function(cfg.sck_pin, GPIO_FUNC_NULL);
	if (gpio_get_function(cfg.mosi_pin) == GPIO_FUNC_SPI)
		gpio_set_function(cfg.mosi_pin, GPIO_FUNC_NULL);
	if (gpio_get_function(cfg.miso_pin) == GPIO_FUNC_SPI)
		gpio_set_function(cfg.miso_pin, GPIO_FUNC_NULL);
	if (gpio_get_function(cfg.cs_pin) == GPIO_FUNC_SIO)
		gpio_set_function(cfg.cs_pin, GPIO_FUNC_NULL);

	if (data.dma_claimed) {
		dma_channel_cleanup(data.tx_dma);
		dma_channel_unclaim(data.tx_dma);
		dma_channel_cleanup(data.rx_dma);
		dma_channel_unclaim(data.rx_dma);
		data.dma_claimed = false;
	}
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
	switch (info) {
		case PN_INFO_SPI_NOR_STATUS:
			*len = 1;
			gpio_put(cfg.cs_pin, 0);
			uint8_t cmd1 = SPI_RDSR;
			spi_write_blocking(data.spi, &cmd1, 1);
			spi_read_blocking(data.spi, 0, buf, *len);
			gpio_put(cfg.cs_pin, 1);
			break;

		case PN_INFO_SPI_NOR_RDID:
			*len = 4;
			gpio_put(cfg.cs_pin, 0);
			cmd1 = SPI_RDID;
			spi_write_blocking(data.spi, &cmd1, 1);
			spi_read_blocking(data.spi, 0, buf, *len);
			gpio_put(cfg.cs_pin, 1);
			break;

		case PN_INFO_SPI_NOR_SFDP:
			*len = 128;
			gpio_put(cfg.cs_pin, 0);
			uint8_t cmd5[5] = {SPI_RDSFDP, 0, 0, 0, 0};
			spi_write_blocking(data.spi, cmd5, sizeof(cmd5));
			spi_read_blocking(data.spi, 0, buf, *len);
			gpio_put(cfg.cs_pin, 1);
			break;

		default:
			return PN_ERR_UNSUPPORTED;
	}

	return PN_ERR_OK;
}

static pn_err_t read(uint32_t block, uint32_t offset, void *buf, uint32_t len) {
	uint32_t addr = block * cfg.sector_bytes + offset;
	gpio_put(cfg.cs_pin, 0);
	uint8_t cmd[4] = {SPI_READ, (addr >> 16) & 0xFF, (addr >> 8) & 0xFF, (addr >> 0) & 0xFF};
	spi_write_blocking(data.spi, cmd, sizeof(cmd));
	spi_read_blocking(data.spi, 0, buf, len);
	gpio_put(cfg.cs_pin, 1);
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
