// Copyright (c) Kuba Szczodrzyński 2026-6-19.

#include "pn_ctrl_tusb.h"

#define PICO_STDIO_USB_RESET_MAGIC_BAUD_RATE 1200

void tud_cdc_rx_cb(uint8_t itf) {
	while (tud_cdc_available()) {
		tud_cdc_write_char(tud_cdc_read_char());
		tud_cdc_write_flush();
	}
}

void tud_cdc_line_coding_cb(uint8_t itf, const cdc_line_coding_t *p_line_coding) {
	if (p_line_coding->bit_rate == PICO_STDIO_USB_RESET_MAGIC_BAUD_RATE) {
		rom_reset_usb_boot_extra(-1, 0, false);
	}
}
