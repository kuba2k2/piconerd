// Copyright (c) Kuba Szczodrzyński 2024-6-12.

#pragma once

#include <stdio.h>
#include <stdlib.h>

#include <hardware/pio.h>

#include "nandc_defs.h"

typedef struct nandc_t {
	PIO pio;
	uint sm;
	float clkdiv;
#if NANDC_USE_DMA
	uint dma;
#endif
} nandc_t;

void nandc_init(nandc_t *nc);
void nandc_deinit(nandc_t *nc);
void nandc_read_addr8(nandc_t *nc, uint8_t command, uint8_t address, uint8_t *read_buf, uint read_len);
uint8_t nandc_read8(nandc_t *nc, uint8_t command);

#define nandc_status(nc)			nandc_read8(nc, CMD_STATUS)
#define nandc_reset(nc)				nandc_read8(nc, CMD_RESET)
#define nandc_read_id(nc, buf)		nandc_read_addr8(nc, CMD_ID_READ, 0x00, buf, NANDC_ID_LEN)
#define nandc_read_id_onfi(nc, buf) nandc_read_addr8(nc, CMD_ID_READ, 0x20, buf, NANDC_ID_ONFI_LEN)
#define nandc_read_uniqid(nc, buf)	nandc_read_addr8(nc, CMD_UNIQID_READ, 0x00, buf, NANDC_UNIQID_LEN)
#define nandc_read_param(nc, buf)	nandc_read_addr8(nc, CMD_PARAM_READ, 0x00, buf, NANDC_PARAM_LEN)

void nandc_read_page(nandc_t *nc, uint page, uint8_t *read_buf, uint read_len, bool cache);
void nandc_read_page_next(nandc_t *nc, uint8_t *read_buf, uint read_len);
void nandc_read_random(nandc_t *nc, uint offset, uint8_t *read_buf, uint read_len);
void nandc_get_feature(nandc_t *nc, uint address, uint8_t *read_buf);
void nandc_set_feature(nandc_t *nc, uint address, uint8_t p1, uint8_t p2, uint8_t p3, uint8_t p4);
uint8_t nandc_block_erase(nandc_t *nc, uint page);
uint8_t nandc_page_program(nandc_t *nc, uint page, const uint8_t *buffer, uint length);

#define nandc_otp_disable(nc) nandc_set_feature(nc, FEATURE_OPERATION_MODE, FEATURE_P1_NORMAL, 0x00, 0x00, 0x00)
#define nandc_otp_enable(nc)  nandc_set_feature(nc, FEATURE_OPERATION_MODE, FEATURE_P1_OTP_OPERATION, 0x00, 0x00, 0x00)
#define nandc_otp_protect(nc) nandc_set_feature(nc, FEATURE_OPERATION_MODE, FEATURE_P1_OTP_PROTECTION, 0x00, 0x00, 0x00)
