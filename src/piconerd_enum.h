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
	PN_INFO_SPI_SD_CSD	   = 0x101,
	PN_INFO_SPI_SD_CID	   = 0x102,
	PN_INFO_SPI_NOR_STATUS = 0x201,
	PN_INFO_SPI_NOR_RDID   = 0x202,
	PN_INFO_SPI_NOR_SFDP   = 0x203,
	PN_INFO_SPI_NOR_OTP	   = 0x204,
} pn_info_t;
