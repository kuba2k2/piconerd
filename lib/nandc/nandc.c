// Copyright (c) Kuba Szczodrzyński 2024-6-12.

#include "nandc_priv.h"

void nandc_init(nandc_t *nc) {
	pio_sm_claim(nc->pio, nc->sm);

	pio_clear_instruction_memory(nc->pio);
	uint program_offset = pio_add_program(nc->pio, &nandc_program);

	gpio_set_dir(PIN_RB, false);
	gpio_pull_up(PIN_RB);

	pio_sm_set_pindirs_with_mask(nc->pio, nc->sm, PINS_INIT_DIR, PINS_ALL);
	pio_sm_set_pins_with_mask(nc->pio, nc->sm, PINS_INIT_VALUE, PINS_INIT_DIR);
	for (uint pin = PIN_IO0; pin <= PIN_WP; pin++) {
		pio_gpio_init(nc->pio, pin);
	}

	{
		pio_sm_config c = nandc_program_get_default_config(program_offset);
		sm_config_set_sideset_pins(&c, PIN_RE);	 // WE#, RE#
		sm_config_set_out_pins(&c, PIN_IO0, 15); // R/B#, WP#, ALE, CLE, WE#, RE#, CE#, IO[7:0]
		sm_config_set_set_pins(&c, PIN_CE, 5);	 // ALE, CLE, WE#, RE#, CE#
		sm_config_set_in_pins(&c, PIN_IO0);		 // IO[7:0]
		sm_config_set_out_shift(&c, true, true, 32);
		sm_config_set_in_shift(&c, true, true, 32);
		sm_config_set_clkdiv(&c, nc->clkdiv);
		pio_sm_init(nc->pio, nc->sm, program_offset, &c);
	}

#if NANDC_USE_DMA
	nc->dma = dma_claim_unused_channel(true);
	{
		dma_channel_config c = dma_channel_get_default_config(nc->dma);
		channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
		channel_config_set_read_increment(&c, false);
		channel_config_set_write_increment(&c, true);
		channel_config_set_dreq(&c, pio_get_dreq(nc->pio, nc->sm, false));
		dma_channel_configure(nc->dma, &c, NULL, &nc->pio->rxf[nc->sm], 0, false);
	}
#endif

	pio_sm_set_enabled(nc->pio, nc->sm, true);
}

void nandc_deinit(nandc_t *nc) {
	pio_sm_set_enabled(nc->pio, nc->sm, false);
	if (pio_sm_is_claimed(nc->pio, nc->sm))
		pio_sm_unclaim(nc->pio, nc->sm);
	pio_clear_instruction_memory(nc->pio);

	for (uint pin = PIN_IO0; pin <= PIN_WP; pin++) {
		gpio_deinit(pin);
	}

#if NANDC_USE_DMA
	dma_channel_cleanup(nc->dma);
	if (dma_channel_is_claimed(nc->dma))
		dma_channel_unclaim(nc->dma);
#endif
}

#if NANDC_USE_DMA
static void nandc_exchange(nandc_t *nc, uint16_t *write_buf, uint8_t *read_buf, uint write_words, uint read_words) {
	pio_sm_clear_fifos(nc->pio, nc->sm);
	uint32_t *write_buf32 = (uint32_t *)write_buf;
	for (uint i = 0; i < write_words; i++) {
		pio_sm_put_blocking(nc->pio, nc->sm, write_buf32[i]);
	}
	uint32_t *read_buf32 = (uint32_t *)read_buf;
	dma_channel_transfer_to_buffer_now(nc->dma, read_buf32, read_words);
	dma_channel_wait_for_finish_blocking(nc->dma);
	nandc_shift_last_word();
}
#else
static void nandc_exchange(nandc_t *nc, uint16_t *write_buf, uint8_t *read_buf, uint write_words, uint read_words) {
	pio_sm_clear_fifos(nc->pio, nc->sm);
	uint32_t *write_buf32 = (uint32_t *)write_buf;
	for (uint i = 0; i < write_words; i++) {
		pio_sm_put_blocking(nc->pio, nc->sm, write_buf32[i]);
	}
	uint32_t *read_buf32 = (uint32_t *)read_buf;
	for (uint i = 0; i < read_words; i++) {
		read_buf32[i] = pio_sm_get_blocking(nc->pio, nc->sm);
	}
	nandc_shift_last_word();
}
#endif

void nandc_read_addr8(nandc_t *nc, uint8_t command, uint8_t address, uint8_t *read_buf, uint read_len) {
	uint16_t write_buf[] = {
		NANDC_WRITE,
		2 - 1,		  // write length
		read_len - 1, // read length
		command | NANDC_CMD,
		address | NANDC_ADDR,
		NANDC_READ,
	};
	nandc_exchange(nc, write_buf, read_buf, NANDC_LENGTH_WORDS(sizeof(write_buf)), NANDC_LENGTH_WORDS(read_len));
}

uint8_t nandc_read8(nandc_t *nc, uint8_t command) {
	uint16_t write_buf[] = {
		NANDC_WRITE,
		1 - 1, // write length
		1 - 1, // read length
		command | NANDC_CMD,
		NANDC_READ | NANDC_DISCARD,
		0x0000,
	};
	uint8_t read_buf[4];
	nandc_exchange(
		nc,
		write_buf,
		read_buf,
		NANDC_LENGTH_WORDS(sizeof(write_buf)),
		NANDC_LENGTH_WORDS(sizeof(read_buf))
	);
	return read_buf[0];
}

void nandc_read_page(nandc_t *nc, uint page, uint8_t *read_buf, uint read_len, bool cache) {
	uint16_t write_buf[] = {
		NANDC_WRITE,
		(cache ? 8 : 7) - 1, // write length
		read_len - 1,		 // read length
		CMD_READ_1 | NANDC_CMD,
		0 | NANDC_ADDR,
		0 | NANDC_ADDR,
		(page >> 0) & 0xFF | NANDC_ADDR,
		(page >> 8) & 0xFF | NANDC_ADDR,
		(page >> 16) & 0xFF | NANDC_ADDR,
		CMD_READ_2 | NANDC_CMD,
		(cache ? (CMD_CACHE_READ_SEQ | NANDC_CMD) : (NANDC_READ | NANDC_DISCARD)),
		NANDC_READ,
	};
	nandc_exchange(nc, write_buf, read_buf, NANDC_LENGTH_WORDS(sizeof(write_buf)), NANDC_LENGTH_WORDS(read_len));
}

void nandc_read_page_next(nandc_t *nc, uint8_t *read_buf, uint read_len) {
	uint16_t write_buf[] = {
		NANDC_WRITE,
		1 - 1,		  // write length
		read_len - 1, // read length
		CMD_CACHE_READ_SEQ | NANDC_CMD,
		NANDC_READ | NANDC_DISCARD,
		0x0000,
	};
	nandc_exchange(nc, write_buf, read_buf, NANDC_LENGTH_WORDS(sizeof(write_buf)), NANDC_LENGTH_WORDS(read_len));
}

void nandc_read_random(nandc_t *nc, uint offset, uint8_t *read_buf, uint read_len) {
	uint16_t write_buf[] = {
		NANDC_WRITE,
		4 - 1,		  // write length
		read_len - 1, // read length
		CMD_RANDOM_READ_1 | NANDC_CMD,
		(offset >> 0) & 0xFF | NANDC_ADDR,
		(offset >> 8) & 0xFF | NANDC_ADDR,
		CMD_RANDOM_READ_2 | NANDC_CMD,
		NANDC_READ,
	};
	nandc_exchange(nc, write_buf, read_buf, NANDC_LENGTH_WORDS(sizeof(write_buf)), NANDC_LENGTH_WORDS(read_len));
}

void nandc_get_feature(nandc_t *nc, uint address, uint8_t *read_buf) {
	uint16_t write_buf[] = {
		NANDC_WRITE,
		2 - 1, // write length
		4 - 1, // read length
		CMD_GET_FEATURE | NANDC_CMD,
		(address >> 0) & 0xFF | NANDC_ADDR,
		NANDC_READ,
	};
	nandc_exchange(nc, write_buf, read_buf, NANDC_LENGTH_WORDS(sizeof(write_buf)), NANDC_LENGTH_WORDS(4));
}

void nandc_set_feature(nandc_t *nc, uint address, uint8_t p1, uint8_t p2, uint8_t p3, uint8_t p4) {
	uint16_t write_buf[] = {
		NANDC_WRITE,
		6 - 1, // write length
		1 - 1, // read length
		CMD_SET_FEATURE | NANDC_CMD,
		(address >> 0) & 0xFF | NANDC_ADDR,
		p1,
		p2,
		p3,
		p4,
		NANDC_READ,
	};
	uint8_t read_buf[4];
	nandc_exchange(
		nc,
		write_buf,
		read_buf,
		NANDC_LENGTH_WORDS(sizeof(write_buf)),
		NANDC_LENGTH_WORDS(sizeof(read_buf))
	);
}

uint8_t nandc_block_erase(nandc_t *nc, uint page) {
	uint16_t write_buf[] = {
		NANDC_WRITE,
		5 - 1, // write length
		1 - 1, // read length
		CMD_BLOCK_ERASE_1 | NANDC_CMD | NANDC_WP,
		(page >> 0) & 0xFF | NANDC_ADDR | NANDC_WP,
		(page >> 8) & 0xFF | NANDC_ADDR | NANDC_WP,
		(page >> 16) & 0xFF | NANDC_ADDR | NANDC_WP,
		CMD_BLOCK_ERASE_2 | NANDC_CMD | NANDC_WP,
		NANDC_READ | NANDC_DISCARD,
		0x0000,
	};
	uint8_t read_buf[4];
	nandc_exchange(
		nc,
		write_buf,
		read_buf,
		NANDC_LENGTH_WORDS(sizeof(write_buf)),
		NANDC_LENGTH_WORDS(sizeof(read_buf))
	);
	sleep_ms(5);
	return nandc_status(nc);
}

uint8_t nandc_page_program(nandc_t *nc, uint page, const uint8_t *buffer, uint length) {
	uint write_len		= (12 + length) * sizeof(uint16_t);
	uint16_t *write_buf = malloc(write_len);

	write_buf[0] = NANDC_WRITE;
	write_buf[1] = 1 + 5 + length + 1 - 1; // write length
	write_buf[2] = 1 - 1;				   // read length
	write_buf[3] = CMD_PAGE_PROGRAM_1 | NANDC_CMD | NANDC_WP;
	write_buf[4] = 0 | NANDC_ADDR | NANDC_WP;
	write_buf[5] = 0 | NANDC_ADDR | NANDC_WP;
	write_buf[6] = (page >> 0) & 0xFF | NANDC_ADDR | NANDC_WP;
	write_buf[7] = (page >> 8) & 0xFF | NANDC_ADDR | NANDC_WP;
	write_buf[8] = (page >> 16) & 0xFF | NANDC_ADDR | NANDC_WP;
	for (uint i = 0; i < length; i++) {
		write_buf[9 + i] = buffer[i] | NANDC_WP;
	}
	write_buf[9 + length]  = CMD_PAGE_PROGRAM_2 | NANDC_CMD | NANDC_WP;
	write_buf[10 + length] = NANDC_READ | NANDC_DISCARD;
	write_buf[11 + length] = 0x0000;

	uint8_t read_buf[4];
	nandc_exchange(nc, write_buf, read_buf, NANDC_LENGTH_WORDS(write_len), NANDC_LENGTH_WORDS(sizeof(read_buf)));
	free(write_buf);
	sleep_ms(5);
	return nandc_status(nc);
}
