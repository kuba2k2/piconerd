// Copyright (c) Kuba Szczodrzyński 2025-9-9.

#include "sdlib_priv.h"

#include <spiutil.h>

static void sd_spi_power_on(sdlib_t *sd);
static void sd_spi_command(sdlib_t *sd, uint8_t cmd, uint32_t arg, uint8_t crc);
static sd_err_t sd_spi_wait_busy(sdlib_t *sd, uint8_t *resp, uint32_t timeout);
static sd_err_t sd_spi_read_r1(sdlib_t *sd, uint8_t *resp);
static sd_err_t sd_spi_read_rx(sdlib_t *sd, uint8_t *resp, uint32_t len);
static sd_err_t sd_spi_read_data(sdlib_t *sd, uint8_t *data, uint32_t len);
static sd_err_t sd_spi_write_data(sdlib_t *sd, const uint8_t *data, uint32_t len, uint8_t token);
static sd_err_t sd_spi_write_stop(sdlib_t *sd);

void sdlib_spi_init(sdlib_t *sd, uint sck, uint mosi, uint miso, uint cs, uint freq) {
	spiu_free(sd->spiu);
	sd->spiu = spiu_init(sck, mosi, miso, cs, freq, /* soft_cs= */ false);
	if (!sd->spiu)
		return;
	spiu_set_crc16(sd->spiu, 0);

	sd->power_on   = sd_spi_power_on;
	sd->command	   = sd_spi_command;
	sd->wait_busy  = sd_spi_wait_busy;
	sd->read_r1	   = sd_spi_read_r1;
	sd->read_rx	   = sd_spi_read_rx;
	sd->read_data  = sd_spi_read_data;
	sd->write_data = sd_spi_write_data;
	sd->write_stop = sd_spi_write_stop;
}

void sdlib_spi_deinit(sdlib_t *sd) {
	spiu_free(sd->spiu);
	sd->spiu = NULL;
}

static void sd_spi_power_on(sdlib_t *sd) {
	uint8_t resp[10];
	spiu_cs_deassert(sd->spiu);
	sleep_ms(10);
	spiu_read(sd->spiu, /* r_data= */ resp, /* r_len= */ 10, /* dma= */ false);
	spiu_cs_free(sd->spiu);
}

static void sd_spi_command(sdlib_t *sd, uint8_t cmd, uint32_t arg, uint8_t crc) {
	uint8_t buf[] = {
		0xFF,
		0x40 | cmd,
		arg >> 24,
		arg >> 16,
		arg >> 8,
		arg >> 0,
		crc | 0x01,
	};
	spiu_write(sd->spiu, /* w_data= */ buf, /* w_len= */ sizeof(buf), /* r_data= */ NULL, /* dma= */ false);
}

static sd_err_t sd_spi_wait_busy(sdlib_t *sd, uint8_t *resp, uint32_t timeout) {
	FOR_TIMEOUT(timeout) {
		spiu_read(sd->spiu, /* r_data= */ resp, /* r_len= */ 1, /* dma= */ false);
		if (resp[0] == 0xFF)
			return SD_ERR_OK;
	}
	return SD_ERR_BUSY_TIMEOUT;
}

static sd_err_t sd_spi_read_r1(sdlib_t *sd, uint8_t *resp) {
	for (uint32_t i = 0; i < 8; i++) {
		spiu_read(sd->spiu, /* r_data= */ resp, /* r_len= */ 1, /* dma= */ false);
		if (resp[0] != 0xFF) {
			if (resp[0] > 1)
				return SD_ERR_BAD_R1;
			return SD_ERR_OK;
		}
	}
	return SD_ERR_CMD_TIMEOUT;
}

static sd_err_t sd_spi_read_rx(sdlib_t *sd, uint8_t *resp, uint32_t len) {
	sd_err_t err;
	if ((err = sd_spi_read_r1(sd, resp)))
		return err;
	spiu_read(sd->spiu, /* r_data= */ &resp[1], /* r_len= */ len - 1, /* dma= */ false);
	return SD_ERR_OK;
}

static sd_err_t sd_spi_read_data(sdlib_t *sd, uint8_t *data, uint32_t len) {
	FOR_TIMEOUT(100) {
		// wait for a start token
		uint8_t resp;
		spiu_read(sd->spiu, /* r_data= */ &resp, /* r_len= */ 1, /* dma= */ false);
		if (resp == 0xFF)
			continue;
		if (resp == CTRL_TOKEN_START)
			goto token_ok;
		return SD_ERR_READ_BAD_TOKEN;
	}
	return SD_ERR_READ_TIMEOUT;

token_ok:
	// read block data and CRC
	spiu_read(sd->spiu, /* r_data= */ data, /* r_len= */ len, /* dma= */ sd->use_dma);
	uint8_t crc[2];
	spiu_read(sd->spiu, /* r_data= */ crc, /* r_len= */ 2, /* dma= */ false);
	if (sd->use_dma) {
		// in DMA mode the CRC16 is calculated in hardware (for free)
		// in non-DMA mode, just ignore the CRC
		uint32_t crc_value = (crc[0] << 8) | (crc[1] << 0);
		if (crc_value != spiu_get_crc(sd->spiu))
			return SD_ERR_READ_BAD_CRC;
	}
	return SD_ERR_OK;
}

static sd_err_t sd_spi_write_data(sdlib_t *sd, const uint8_t *data, uint32_t len, uint8_t token) {
	// write a start token
	spiu_write(sd->spiu, /* w_data= */ &token, /* w_len= */ 1, /* r_data= */ NULL, /* dma= */ false);

	// write block data and CRC
	spiu_write(sd->spiu, /* w_data= */ data, /* w_len= */ len, /* r_data= */ NULL, /* dma= */ sd->use_dma);
	uint16_t crc = 0xFFFF;
	if (sd->use_dma) {
		// in DMA mode the CRC16 can be calculated in hardware (for free)
		// in non-DMA mode, write a dummy CRC
		crc = spiu_get_crc(sd->spiu);
		crc = (crc >> 8) | (crc << 8);
	}
	spiu_write(sd->spiu, /* w_data= */ &crc, /* w_len= */ 2, /* r_data= */ NULL, /* dma= */ false);

	FOR_TIMEOUT(250) {
		// wait for a data accepted token
		uint8_t resp;
		spiu_read(sd->spiu, /* r_data= */ &resp, /* r_len= */ 1, /* dma= */ false);
		if (resp == 0xFF)
			continue;
		resp = resp & 0x1F;
		if (resp == CTRL_DATA_ACCEPTED)
			return SD_ERR_OK;
		if (resp == CTRL_DATA_CRC_ERROR)
			return SD_ERR_WRITE_BAD_CRC;
		if (resp == CTRL_DATA_WRITE_ERROR)
			return SD_ERR_WRITE_ERROR;
		return SD_ERR_WRITE_BAD_TOKEN;
	}
	return SD_ERR_WRITE_TIMEOUT;
}

static sd_err_t sd_spi_write_stop(sdlib_t *sd) {
	uint8_t resp;
	// write a stop token
	uint8_t token = CTRL_TOKEN_STOP;
	spiu_write(sd->spiu, /* w_data= */ &token, /* w_len= */ 1, /* r_data= */ &resp, /* dma= */ false);
	// read one dummy byte
	spiu_read(sd->spiu, /* r_data= */ &resp, /* r_len= */ 1, /* dma= */ false);
	return SD_ERR_OK;
}
