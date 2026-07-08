// Copyright (c) Kuba Szczodrzyński 2026-7-8.

#include "piconerd.h"

pn_err_t pn_cmd_check_hdr(const pn_packet_t *pkt) {
	if (pkt->hdr.magic != PN_CMD_MAGIC)
		return PN_ERR_BAD_MAGIC;
	if (pkt->hdr.len > sizeof(*pkt))
		return PN_ERR_DATA_TOO_LONG;
	return PN_ERR_OK;
}

pn_err_t pn_cmd_handle(pn_packet_t *pkt) {
	pn_err_t err	  = PN_ERR_OK;
	uint32_t data_len = sizeof(pkt->data);

	switch (pkt->hdr.cmd) {
		case PN_CMD_VERSION:
			break;

		case PN_CMD_MODE_LIST:
			break;

		case PN_CMD_MODE_GET:
			if (!pn.mode)
				return PN_ERR_BAD_MODE;
			pkt->config.mode = pn.mode->index;
			memcpy(&pkt->config.data, pn.mode->config, pn.mode->config_len);
			pkt->hdr.len = sizeof(pkt->config) + pn.mode->config_len;
			return PN_ERR_OK;

		case PN_CMD_MODE_SET:
			if (pkt->hdr.len < sizeof(pkt->config))
				return PN_ERR_DATA_TOO_SHORT;
			return pn_mode_config(
				pkt->config.mode,
				pkt->config.data,
				pkt->hdr.len - sizeof(pkt->hdr) - sizeof(pkt->config.mode)
			);

		case PN_CMD_GET_DEVICE:
			if (!pn.mode)
				return PN_ERR_BAD_MODE;
			pkt->hdr.len = sizeof(pkt->device);
			strncpy2(pkt->device.mode, pn.mode->name, sizeof(pkt->device.mode));
			return pn.mode->ops.get_capacity(&pkt->device.block_count, &pkt->device.block_size);

		case PN_CMD_GET_INFO:
			if (!pn.mode)
				return PN_ERR_BAD_MODE;
			if (pkt->hdr.len < sizeof(pkt->info))
				return PN_ERR_DATA_TOO_SHORT;
			err			 = pn.mode->ops.get_info(pkt->info.info, pkt->info.cached, pkt->info.data, &data_len);
			pkt->hdr.len = sizeof(pkt->info) + data_len;
			return err;

		case PN_CMD_WRITE_ENABLE:
			if (pkt->hdr.len < sizeof(pkt->flag))
				pkt->flag.flag = pn.write_enable;
			else
				pn.write_enable = pkt->flag.flag;
			pkt->hdr.len = sizeof(pkt->flag);
			return PN_ERR_OK;

		case PN_CMD_ALLOW_MOUNT:
			if (pkt->hdr.len < sizeof(pkt->flag))
				pkt->flag.flag = pn.allow_mount;
			else
				pn.allow_mount = pkt->flag.flag;
			pkt->hdr.len = sizeof(pkt->flag);
			return PN_ERR_OK;

		case PN_CMD_BLOCK_READ:
			if (!pn.mode)
				return PN_ERR_BAD_MODE;
			if (pkt->hdr.len < sizeof(pkt->block_len))
				return PN_ERR_DATA_TOO_SHORT;
			if (pkt->block_len.len > sizeof(*pkt) - sizeof(pkt->block_data))
				return PN_ERR_DATA_TOO_LONG;
			break;

		case PN_CMD_BLOCK_WRITE:
			if (!pn.mode)
				return PN_ERR_BAD_MODE;
			if (pkt->hdr.len < sizeof(pkt->block_data))
				return PN_ERR_DATA_TOO_SHORT;
			break;
	}

	return PN_ERR_BAD_CMD;
}
