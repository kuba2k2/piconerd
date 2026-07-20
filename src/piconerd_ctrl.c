// Copyright (c) Kuba Szczodrzyński 2026-7-8.

#include "piconerd.h"

pn_err_t pn_cmd_handle(pn_packet_t *pkt, uint32_t read_len) {
	// return if header not received yet
	if (read_len < sizeof(pkt->hdr))
		return PN_ERR_NO_RESPONSE;

	// otherwise validate header
	if (pkt->hdr.magic != PN_CMD_MAGIC)
		return PN_ERR_BAD_MAGIC;
	if (pkt->hdr.len > sizeof(*pkt))
		return PN_ERR_DATA_TOO_LONG;

	// return if data not received yet
	if (read_len < pkt->hdr.len)
		return PN_ERR_NO_RESPONSE;

	pn_err_t err	  = PN_ERR_OK;
	uint32_t data_len = sizeof(pkt->data);

	switch (pkt->hdr.cmd) {
		case PN_CMD_VERSION:
			// Request: (none) / Response: version
			break;

		case PN_CMD_MODE_LIST:
			// Request: (none) / Response: mode_list
			break;

		case PN_CMD_MODE_GET:
			// Request: (none) / Response: config
			if (!pn.mode)
				return PN_ERR_BAD_MODE;
			pkt->config.mode = pn.mode->index;
			memcpy(&pkt->config.data, pn.mode->config, pn.mode->config_len);
			pkt->hdr.len = sizeof(pkt->config) + pn.mode->config_len;
			return PN_ERR_OK;

		case PN_CMD_MODE_SET:
			// Request: config / Response: (none)
			if (pkt->hdr.len < sizeof(pkt->config))
				return PN_ERR_DATA_TOO_SHORT;
			data_len	 = pkt->hdr.len - sizeof(pkt->config);
			pkt->hdr.len = sizeof(pkt->hdr);
			return pn_mode_config(
				/* index= */ pkt->config.mode,
				/* config= */ pkt->config.data,
				/* len= */ data_len
			);

		case PN_CMD_GET_DEVICE:
			// Request: (none) / Response: device
			if (!pn.mode)
				return PN_ERR_BAD_MODE;
			pkt->hdr.len = sizeof(pkt->device);
			strncpy2(pkt->device.mode, pn.mode->name, sizeof(pkt->device.mode));
			return pn.mode->ops.get_capacity(&pkt->device.block_count, &pkt->device.block_size);

		case PN_CMD_GET_INFO:
			// Request: info / Response: info
			if (!pn.mode)
				return PN_ERR_BAD_MODE;
			if (pkt->hdr.len < sizeof(pkt->info))
				return PN_ERR_DATA_TOO_SHORT;
			err			 = pn.mode->ops.get_info(pkt->info.info, pkt->info.cached, pkt->info.data, &data_len);
			pkt->hdr.len = sizeof(pkt->info) + data_len;
			return err;

		case PN_CMD_WRITE_ENABLE:
			// Request: (none),flag / Response: flag
			if (pkt->hdr.len < sizeof(pkt->flag))
				pkt->flag.flag = pn.write_enable;
			else
				pn.write_enable = pkt->flag.flag;
			pkt->hdr.len = sizeof(pkt->flag);
			return PN_ERR_OK;

		case PN_CMD_ALLOW_MOUNT:
			// Request: (none),flag / Response: flag
			if (pkt->hdr.len < sizeof(pkt->flag))
				pkt->flag.flag = pn.allow_mount;
			else
				pn.allow_mount = pkt->flag.flag;
			pkt->hdr.len = sizeof(pkt->flag);
			return PN_ERR_OK;

		case PN_CMD_BLOCK_READ:
			// Request: block_len / Response: block_data
			if (!pn.mode)
				return PN_ERR_BAD_MODE;
			if (pkt->hdr.len < sizeof(pkt->block_len))
				return PN_ERR_DATA_TOO_SHORT;
			if (pkt->block_len.length > sizeof(*pkt) - sizeof(pkt->block_data))
				return PN_ERR_DATA_TOO_LONG;
			pkt->hdr.len = sizeof(pkt->block_data) + pkt->block_len.length;
			return pn.mode->ops.read(
				/* block= */ pkt->block_len.block,
				/* offset= */ pkt->block_len.offset,
				/* buf= */ pkt->block_data.data,
				/* len= */ pkt->block_len.length
			);

		case PN_CMD_BLOCK_WRITE:
			// Request: block_data / Response: block_len
			if (!pn.mode)
				return PN_ERR_BAD_MODE;
			if (pkt->hdr.len < sizeof(pkt->block_data))
				return PN_ERR_DATA_TOO_SHORT;
			err = pn.mode->ops.write(
				/* block= */ pkt->block_data.block,
				/* offset= */ pkt->block_data.offset,
				/* buf= */ pkt->block_data.data,
				/* len= */ pkt->hdr.len - sizeof(pkt->block_data)
			);
			pkt->hdr.len = sizeof(pkt->block_len);
			return err;

		case PN_CMD_BENCHMARK:
			// Request: benchmark / Response: benchmark
			if (pkt->hdr.len < sizeof(pkt->benchmark))
				return PN_ERR_DATA_TOO_SHORT;
			pkt->hdr.len = sizeof(pkt->benchmark);
			return pn_mode_benchmark(pkt);
	}

	return PN_ERR_BAD_CMD;
}
