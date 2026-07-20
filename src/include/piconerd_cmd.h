// Copyright (c) Kuba Szczodrzyński 2026-7-8.

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "piconerd_types.h"

#define PN_CMD_MAGIC	0x4452454E
#define PN_CMD_PROTOCOL 1
#define PN_CMD_PKT_SIZE (64 + 16384)

typedef enum __attribute__((packed)) pn_cmd_t {
	PN_CMD_VERSION		= 0x01, //!< Request: (none) / Response: version
	PN_CMD_MODE_LIST	= 0x11, //!< Request: (none) / Response: mode_list
	PN_CMD_MODE_GET		= 0x12, //!< Request: (none) / Response: config
	PN_CMD_MODE_SET		= 0x13, //!< Request: config / Response: (none)
	PN_CMD_GET_DEVICE	= 0x20, //!< Request: (none) / Response: device
	PN_CMD_GET_INFO		= 0x21, //!< Request: info / Response: info
	PN_CMD_WRITE_ENABLE = 0x30, //!< Request: (none),flag / Response: flag
	PN_CMD_ALLOW_MOUNT	= 0x31, //!< Request: (none),flag / Response: flag
	PN_CMD_BLOCK_READ	= 0x40, //!< Request: block_len / Response: block_data
	PN_CMD_BLOCK_WRITE	= 0x41, //!< Request: block_data / Response: block_len
	PN_CMD_BENCHMARK	= 0x50, //!< Request: benchmark / Response: benchmark
} pn_cmd_t;

typedef struct __attribute__((packed)) pn_cmd_hdr_t {
	uint32_t magic;
	uint16_t len;
	pn_cmd_t cmd;
	pn_err_t err;
} pn_cmd_hdr_t;

typedef union pn_packet_t {
	uint8_t buf[PN_CMD_PKT_SIZE];

	struct {
		pn_cmd_hdr_t hdr;
		uint8_t data[PN_CMD_PKT_SIZE - sizeof(pn_cmd_hdr_t)];
	};

	struct __attribute__((packed)) {
		pn_cmd_hdr_t hdr;
		uint8_t protocol;
		uint16_t data_size;
		char version[16];
	} version;

	struct __attribute__((packed)) {
		pn_cmd_hdr_t hdr;
	} mode_list;

	struct __attribute__((packed)) {
		pn_cmd_hdr_t hdr;
		uint8_t mode;
		uint8_t data[];
	} config;

	struct {
		pn_cmd_hdr_t hdr;
		char mode[16];
		char name[32];
		uint32_t block_count;
		uint16_t block_size;
	} device;

	struct __attribute__((packed)) {
		pn_cmd_hdr_t hdr;
		pn_info_t info;
		bool cached;
		uint8_t data[];
	} info;

	struct __attribute__((packed)) {
		pn_cmd_hdr_t hdr;
		bool flag;
	} flag;

	struct __attribute__((packed)) {
		pn_cmd_hdr_t hdr;
		uint32_t block;
		uint32_t offset;
		uint32_t length;
	} block_len;

	struct __attribute__((packed)) {
		pn_cmd_hdr_t hdr;
		uint32_t block;
		uint32_t offset;
		uint8_t data[];
	} block_data;

	struct __attribute__((packed)) {
		pn_cmd_hdr_t hdr;
		uint32_t start_block;
		uint32_t chunk_blocks;
		uint32_t timeout_ms;
		uint32_t total_bytes;
		uint32_t total_usec;
	} benchmark;
} pn_packet_t;
