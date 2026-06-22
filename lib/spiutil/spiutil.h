// Copyright (c) Kuba Szczodrzyński 2026-6-22.

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <sys/types.h>

typedef struct spiu_t spiu_t;

// spiutil_*.c
spiu_t *spiu_init(uint sck, uint mosi, uint miso, uint cs, uint freq, bool soft_cs);
void spiu_free(spiu_t *spiu);
void spiu_cs_assert(spiu_t *spiu);
void spiu_cs_deassert(spiu_t *spiu);
void spiu_cs_free(spiu_t *spiu);
void spiu_set_crc16(spiu_t *spiu, uint32_t init);
uint32_t spiu_get_crc(spiu_t *spiu);
void spiu_read(spiu_t *spiu, void *r_data, uint32_t r_len, bool dma);
void spiu_write(spiu_t *spiu, const void *w_data, uint32_t w_len, void *r_data, bool dma);
void spiu_write_read(spiu_t *spiu, const void *w_data, uint32_t w_len, void *r_data, uint32_t r_len, bool dma);
