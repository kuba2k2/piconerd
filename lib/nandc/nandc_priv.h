// Copyright (c) Kuba Szczodrzyński 2024-6-12.

#pragma once

#include "nandc.h"
#include "nandc_defs.h"

#include <lt_logger.h>
#include <nandc.pio.h>

#include <hardware/dma.h>
#include <pico/time.h>

#define PIN_IO0 2
#define PIN_IO1 3
#define PIN_IO2 4
#define PIN_IO3 5
#define PIN_IO4 6
#define PIN_IO5 7
#define PIN_IO6 8
#define PIN_IO7 9
#define PIN_CE	10
#define PIN_RE	11
#define PIN_WE	12
#define PIN_CLE 13
#define PIN_ALE 14
#define PIN_WP	15
#define PIN_RB	16

#define PINS_ALL		(0b11111111111111100) // R/B#, WP#, ALE, CLE, WE#, RE#, CE#, IO[7:0]
#define PINS_INIT_DIR	(0b01111110000000000) // WP#, ALE, CLE, WE#, RE#, CE#
#define PINS_INIT_VALUE (0b00001110000000000) // WP#

#define NANDC_CMD  (1 << (PIN_CLE - PIN_IO0))
#define NANDC_ADDR (1 << (PIN_ALE - PIN_IO0))
#define NANDC_WP   (1 << (PIN_WP - PIN_IO0))

#define NANDC_WRITE	  (0b011111111111111)
#define NANDC_READ	  (0b011111100000000)
#define NANDC_DISCARD (1 << 15)

#define NANDC_LENGTH_WORDS(x) (((x) - 1) / 4 + 1)

#define nandc_shift_last_word()                                     \
	do {                                                            \
		uint read_len = write_buf[2];                               \
		if (read_len % 4 != 3) {                                    \
			read_buf32[read_words - 1] >>= 24 - (read_len % 4) * 8; \
		}                                                           \
	} while (0)
