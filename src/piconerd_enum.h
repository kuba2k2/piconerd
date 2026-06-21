// Copyright (c) Kuba Szczodrzyński 2026-6-21.

#pragma once

typedef enum pn_err_t {
	PN_ERR_MIN = -100,
	PN_ERR_UNSUPPORTED,
	PN_ERR_UNINITIALIZED,
	PN_ERR_BAD_MODE,
	PN_ERR_BAD_CONFIG,
	PN_ERR_BAD_GPIO,
	PN_ERR_FAILED,
	PN_ERR_OK = 0,
} pn_err_t;

typedef enum pn_info_t {
	PN_INFO_SPI_SD_CSD = 0x1001,
	PN_INFO_SPI_SD_CID = 0x1002,
} pn_info_t;
