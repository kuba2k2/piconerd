// Copyright (c) Kuba Szczodrzyński 2026-7-8.

#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum __attribute__((packed)) pn_err_t {
	PN_ERR_OK = 0,
	PN_ERR_HDR_TOO_SHORT,
	PN_ERR_BAD_MAGIC,
	PN_ERR_DATA_TOO_LONG,
	PN_ERR_DATA_TOO_SHORT,
	PN_ERR_BAD_CMD,
	PN_ERR_UNSUPPORTED = 0x10,
	PN_ERR_BAD_MODE,
	PN_ERR_BAD_CONFIG,
	PN_ERR_BAD_GPIO,
	PN_ERR_FAILED,
	PN_ERR_CONFIG_REQUIRED,
	PN_ERR_NO_RESPONSE = 255,
} pn_err_t;

typedef enum __attribute__((packed)) pn_info_t {
	PN_INFO_SPI_SD_CSD	   = 0x101,
	PN_INFO_SPI_SD_CID	   = 0x102,
	PN_INFO_SPI_NOR_STATUS = 0x201,
	PN_INFO_SPI_NOR_RDID   = 0x202,
	PN_INFO_SPI_NOR_SFDP   = 0x203,
	PN_INFO_SPI_NOR_OTP	   = 0x204,
	PN_INFO_NAND_STATUS	   = 0x301,
	PN_INFO_NAND_ID		   = 0x302,
	PN_INFO_NAND_ID_ONFI   = 0x303,
	PN_INFO_NAND_PARAM	   = 0x304,
	PN_INFO_NAND_UNIQID	   = 0x305,
} pn_info_t;

typedef struct __attribute__((packed)) pn_device_t {
	uint32_t block_count;
	uint16_t block_size;
	uint16_t read_bytes;
	uint16_t write_bytes;
	uint16_t erase_bytes;
	char vendor[16];
	char product[32];
} pn_device_t;

typedef struct pn_mode_t {
	uint8_t index;
	const char *name;

	void *config;
	uint32_t config_len;

	struct {
		pn_err_t (*load)(const void *config, uint32_t len);
		void (*unload)();

		pn_err_t (*get_info)(pn_info_t info, bool cached, void *buf, uint32_t *len);
		pn_err_t (*read)(uint64_t addr, void *buf, uint32_t len);
		pn_err_t (*write)(uint64_t addr, void *buf, uint32_t len);
	} ops;

	pn_device_t *device;

	struct pn_mode_t *next;
} pn_mode_t;
