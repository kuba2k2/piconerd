// Copyright (c) Kuba Szczodrzyński 2026-6-22.

#include "spiutil.h"

#include <hardware/dma.h>
#include <hardware/gpio.h>
#include <hardware/spi.h>
#include <stdlib.h>

typedef struct spiu_t {
	spi_inst_t *inst;
	uint sck;
	uint mosi;
	uint miso;
	uint cs;
	bool soft_cs;
	uint8_t w_fill;

	uint tx_dma;
	uint rx_dma;
	dma_channel_config tx_config;
	dma_channel_config rx_config;

	bool use_crc16;
	uint32_t crc_init;
} spiu_t;

spiu_t *spiu_init(uint sck, uint mosi, uint miso, uint cs, uint freq, bool soft_cs) {
	spi_inst_t *inst;
	if ((sck == 2 || sck == 6 || sck == 18) && (mosi == 3 || mosi == 7 || mosi == 19) &&
		(miso == 4 || miso == 16 || miso == 20) && (cs == 5 || cs == 17 || cs == 21)) {
		inst = spi0;
	} else if ((sck == 10 || sck == 14 || sck == 26) && (mosi == 11 || mosi == 15 || mosi == 27) &&
			   (miso == 8 || miso == 12 || miso == 28) && (cs == 9 || cs == 13)) {
		inst = spi1;
	} else {
		return NULL;
	}

	spiu_t *spiu = calloc(1, sizeof(*spiu));
	if (!spiu)
		return NULL;

	spiu->inst	  = inst;
	spiu->sck	  = sck;
	spiu->mosi	  = mosi;
	spiu->miso	  = miso;
	spiu->cs	  = cs;
	spiu->soft_cs = soft_cs;
	spiu->w_fill  = 0xFF;

	if (soft_cs) {
		gpio_put(spiu->cs, 1);
		gpio_set_dir(spiu->cs, true);
	}

	spi_init(spiu->inst, freq);
	spi_set_format(spiu->inst, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
	gpio_set_function(spiu->sck, GPIO_FUNC_SPI);
	gpio_set_function(spiu->mosi, GPIO_FUNC_SPI);
	gpio_set_function(spiu->miso, GPIO_FUNC_SPI);
	gpio_set_function(spiu->cs, soft_cs ? GPIO_FUNC_SIO : GPIO_FUNC_SPI);
	gpio_set_pulls(spiu->miso, true, false);

	spiu->tx_dma	= dma_claim_unused_channel(true);
	spiu->rx_dma	= dma_claim_unused_channel(true);
	spiu->tx_config = dma_channel_get_default_config(spiu->tx_dma);
	spiu->rx_config = dma_channel_get_default_config(spiu->rx_dma);

	channel_config_set_transfer_data_size(&spiu->tx_config, DMA_SIZE_8);
	channel_config_set_transfer_data_size(&spiu->rx_config, DMA_SIZE_8);
	channel_config_set_dreq(&spiu->tx_config, spi_get_dreq(spiu->inst, true));
	channel_config_set_dreq(&spiu->rx_config, spi_get_dreq(spiu->inst, false));
	channel_config_set_write_increment(&spiu->tx_config, false);
	channel_config_set_read_increment(&spiu->rx_config, false);

	return spiu;
}

void spiu_free(spiu_t *spiu) {
	if (spiu == NULL)
		return;

	spi_deinit(spiu->inst);
	gpio_set_function(spiu->sck, GPIO_FUNC_NULL);
	gpio_set_function(spiu->mosi, GPIO_FUNC_NULL);
	gpio_set_function(spiu->miso, GPIO_FUNC_NULL);
	gpio_set_function(spiu->cs, GPIO_FUNC_NULL);
	gpio_set_pulls(spiu->miso, false, false);

	dma_channel_cleanup(spiu->tx_dma);
	dma_channel_unclaim(spiu->tx_dma);
	dma_channel_cleanup(spiu->rx_dma);
	dma_channel_unclaim(spiu->rx_dma);

	free(spiu);
}

void spiu_cs_assert(spiu_t *spiu) {
	gpio_set_dir(spiu->cs, true);
	gpio_put(spiu->cs, 0);
	gpio_set_function(spiu->cs, GPIO_FUNC_SIO);
}

void spiu_cs_deassert(spiu_t *spiu) {
	gpio_set_dir(spiu->cs, true);
	gpio_put(spiu->cs, 1);
	gpio_set_function(spiu->cs, GPIO_FUNC_SIO);
}

void spiu_cs_free(spiu_t *spiu) {
	gpio_put(spiu->cs, 1);
	gpio_set_function(spiu->cs, spiu->soft_cs ? GPIO_FUNC_SIO : GPIO_FUNC_SPI);
}

void spiu_set_crc16(spiu_t *spiu, uint32_t init) {
	spiu->use_crc16 = true;
	spiu->crc_init	= init;
	channel_config_set_sniff_enable(&spiu->tx_config, true);
	channel_config_set_sniff_enable(&spiu->rx_config, true);
}

uint32_t spiu_get_crc(spiu_t *spiu) {
	return dma_sniffer_get_data_accumulator();
}

void spiu_read(spiu_t *spiu, void *r_data, uint32_t r_len, bool dma) {
	if (spiu->soft_cs)
		gpio_put(spiu->cs, 0);
	if (!dma) {
		// use SPI directly
		spi_read_blocking(spiu->inst, spiu->w_fill, r_data, r_len);
	} else {
		// configure DMA
		channel_config_set_read_increment(&spiu->tx_config, false);
		channel_config_set_write_increment(&spiu->rx_config, true);
		dma_channel_configure(spiu->tx_dma, &spiu->tx_config, &spi0_hw->dr, &spiu->w_fill, r_len, false);
		dma_channel_configure(spiu->rx_dma, &spiu->rx_config, r_data, &spi0_hw->dr, r_len, false);
		if (spiu->use_crc16) {
			// switch the DMA sniffer to RX and reset it
			dma_sniffer_enable(spiu->rx_dma, DMA_SNIFF_CTRL_CALC_VALUE_CRC16, false);
			dma_sniffer_set_data_accumulator(spiu->crc_init);
		}
		// start TX and RX channels and wait for them to finish
		dma_start_channel_mask((1 << spiu->tx_dma) | (1 << spiu->rx_dma));
		dma_channel_wait_for_finish_blocking(spiu->tx_dma);
		dma_channel_wait_for_finish_blocking(spiu->rx_dma);
	}
	if (spiu->soft_cs)
		gpio_put(spiu->cs, 1);
}

void spiu_write(spiu_t *spiu, const void *w_data, uint32_t w_len, void *r_data, bool dma) {
	if (spiu->soft_cs)
		gpio_put(spiu->cs, 0);
	if (!dma) {
		// use SPI directly
		if (r_data != NULL)
			spi_write_read_blocking(spiu->inst, w_data, r_data, w_len);
		else
			spi_write_blocking(spiu->inst, w_data, w_len);
	} else {
		// configure DMA
		channel_config_set_read_increment(&spiu->tx_config, true);
		channel_config_set_write_increment(&spiu->rx_config, r_data ? true : false);
		static uint8_t dummy;
		dma_channel_configure(spiu->tx_dma, &spiu->tx_config, &spi0_hw->dr, w_data, w_len, false);
		dma_channel_configure(spiu->rx_dma, &spiu->rx_config, r_data ? r_data : &dummy, &spi0_hw->dr, w_len, false);
		if (spiu->use_crc16) {
			// switch the DMA sniffer to TX and reset it
			dma_sniffer_enable(spiu->tx_dma, DMA_SNIFF_CTRL_CALC_VALUE_CRC16, false);
			dma_sniffer_set_data_accumulator(spiu->crc_init);
		}
		// start TX and RX channels and wait for them to finish
		dma_start_channel_mask((1 << spiu->tx_dma) | (1 << spiu->rx_dma));
		dma_channel_wait_for_finish_blocking(spiu->tx_dma);
		dma_channel_wait_for_finish_blocking(spiu->rx_dma);
	}
	if (spiu->soft_cs)
		gpio_put(spiu->cs, 1);
}

void spiu_write_read(spiu_t *spiu, const void *w_data, uint32_t w_len, void *r_data, uint32_t r_len, bool dma) {
	if (spiu->soft_cs)
		gpio_put(spiu->cs, 0);
	if (!dma) {
		// use SPI directly
		spi_write_blocking(spiu->inst, w_data, w_len);
		spi_read_blocking(spiu->inst, spiu->w_fill, r_data, r_len);
	} else {
		// configure DMA for write
		channel_config_set_read_increment(&spiu->tx_config, true);
		channel_config_set_write_increment(&spiu->rx_config, false);
		static uint8_t dummy;
		dma_channel_configure(spiu->tx_dma, &spiu->tx_config, &spi0_hw->dr, w_data, w_len, false);
		dma_channel_configure(spiu->rx_dma, &spiu->rx_config, &dummy, &spi0_hw->dr, w_len, false);
		// start TX and RX channels and wait for them to finish
		dma_start_channel_mask((1 << spiu->tx_dma) | (1 << spiu->rx_dma));
		dma_channel_wait_for_finish_blocking(spiu->tx_dma);
		dma_channel_wait_for_finish_blocking(spiu->rx_dma);

		// configure DMA for read
		channel_config_set_read_increment(&spiu->tx_config, false);
		channel_config_set_write_increment(&spiu->rx_config, true);
		dma_channel_configure(spiu->tx_dma, &spiu->tx_config, &spi0_hw->dr, &spiu->w_fill, r_len, false);
		dma_channel_configure(spiu->rx_dma, &spiu->rx_config, r_data, &spi0_hw->dr, r_len, false);
		if (spiu->use_crc16) {
			// switch the DMA sniffer to RX and reset it
			dma_sniffer_enable(spiu->rx_dma, DMA_SNIFF_CTRL_CALC_VALUE_CRC16, false);
			dma_sniffer_set_data_accumulator(spiu->crc_init);
		}
		// start TX and RX channels and wait for them to finish
		dma_start_channel_mask((1 << spiu->tx_dma) | (1 << spiu->rx_dma));
		dma_channel_wait_for_finish_blocking(spiu->tx_dma);
		dma_channel_wait_for_finish_blocking(spiu->rx_dma);
	}
	if (spiu->soft_cs)
		gpio_put(spiu->cs, 1);
}
