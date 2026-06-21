// Copyright (c) Kuba Szczodrzyński 2025-4-24.

#include "piconerd.h"

void hexdump(const uint8_t *buf, size_t len) {
	size_t pos = 0;
	while (pos < len) {
		// print hex offset
		printf("%06zx ", pos);
		// calculate current line width
		uint8_t lineWidth = (len - pos) > 16 ? 16 : (len - pos);
		// print hexadecimal representation
		for (size_t i = 0; i < lineWidth; i++) {
			if (i % 8 == 0) {
				printf(" ");
			}
			printf("%02x ", buf[pos + i]);
		}
		// print ascii representation
		printf(" |");
		for (size_t i = 0; i < lineWidth; i++) {
			char c = buf[pos + i];
			putchar((c >= 0x20 && c <= 0x7f) ? c : '.');
		}
		puts("|\r");
		pos += lineWidth;
	}
}

#define ENUM_STR(name) \
	case name:         \
		return #name

const char *pn_error_str(pn_err_t err) {
	switch (err) {
		ENUM_STR(PN_ERR_MIN);
		ENUM_STR(PN_ERR_UNSUPPORTED);
		ENUM_STR(PN_ERR_UNINITIALIZED);
		ENUM_STR(PN_ERR_BAD_MODE);
		ENUM_STR(PN_ERR_BAD_CONFIG);
		ENUM_STR(PN_ERR_BAD_GPIO);
		ENUM_STR(PN_ERR_FAILED);
		ENUM_STR(PN_ERR_OK);
	}
}

spi_inst_t *spi_get_inst(uint sck, uint tx, uint rx, uint cs) {
	if ((sck == 2 || sck == 6 || sck == 18) && (tx == 3 || tx == 7 || tx == 19) && (rx == 4 || rx == 16 || rx == 20) &&
		(cs == 5 || cs == 17 || cs == 21)) {
		return spi0;
	}
	if ((sck == 10 || sck == 14 || sck == 26) && (tx == 11 || tx == 15 || tx == 27) &&
		(rx == 8 || rx == 12 || rx == 28) && (cs == 9 || cs == 13)) {
		return spi1;
	}
	return NULL;
}
