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

void strncpy2(char *dst, const char *src, size_t size) {
	strncpy(dst, src, size - 1);
	dst[size - 1] = '\0';
}

// https://graphics.stanford.edu/~seander/bithacks.html#RoundUpPowerOf2
uint32_t round_up_2pow(uint32_t v) {
	v--;
	v |= v >> 1;
	v |= v >> 2;
	v |= v >> 4;
	v |= v >> 8;
	v |= v >> 16;
	v++;
	return v;
}

#define ENUM_STR(name) \
	case name:         \
		return #name

const char *pn_error_str(pn_err_t err) {
	switch (err) {
		ENUM_STR(PN_ERR_OK);
		ENUM_STR(PN_ERR_HDR_TOO_SHORT);
		ENUM_STR(PN_ERR_BAD_MAGIC);
		ENUM_STR(PN_ERR_DATA_TOO_LONG);
		ENUM_STR(PN_ERR_DATA_TOO_SHORT);
		ENUM_STR(PN_ERR_BAD_CMD);
		ENUM_STR(PN_ERR_UNSUPPORTED);
		ENUM_STR(PN_ERR_BAD_MODE);
		ENUM_STR(PN_ERR_BAD_CONFIG);
		ENUM_STR(PN_ERR_BAD_GPIO);
		ENUM_STR(PN_ERR_FAILED);
		ENUM_STR(PN_ERR_CONFIG_REQUIRED);
		ENUM_STR(PN_ERR_NO_RESPONSE);
	}
}
