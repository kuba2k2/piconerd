// Copyright (c) Kuba Szczodrzyński 2026-6-19.

#include "piconerd.h"

typedef enum pn_vendor_req_t {
	REQ_RESET_BOOTSEL = RESET_REQUEST_BOOTSEL,
	REQ_GET_ERROR	  = 0x10, // IN
	REQ_MODE_LIST	  = 0x11, // IN
	REQ_MODE_CONFIG	  = 0x12, // IN/OUT
	REQ_GET_NAME	  = 0x20, // IN
	REQ_GET_CAPACITY  = 0x21, // IN
	REQ_GET_INFO	  = 0x22, // IN
	REQ_WRITE_ENABLE  = 0x30, // IN/OUT
	REQ_ALLOW_MOUNT	  = 0x31, // IN/OUT
} pn_vendor_req_t;

static const char *stages[] = {
	[CONTROL_STAGE_IDLE]  = "IDLE",
	[CONTROL_STAGE_SETUP] = "SETUP",
	[CONTROL_STAGE_DATA]  = "DATA",
	[CONTROL_STAGE_ACK]	  = "ACK",
};

static struct {
	int32_t err;
	uint32_t len;
	uint8_t buf[1026];
} data;

static inline bool vendor_setup_in(uint8_t rhport, const tusb_control_request_t *req);
static inline bool vendor_setup_out(uint8_t rhport, const tusb_control_request_t *req);
static inline bool vendor_data_out(uint8_t rhport, const tusb_control_request_t *req);

bool tud_vendor_control_xfer_cb(uint8_t rhport, uint8_t stage, const tusb_control_request_t *req) {
	LT_V(
		"CTRL - stage=%s, bmRequestType=0x%02x, bRequest=0x%02x, wValue=%u, wIndex=%u, wLength=%u",
		stages[stage],
		req->bmRequestType,
		req->bRequest,
		req->wValue,
		req->wIndex,
		req->wLength
	);

	const uint8_t direction = req->bmRequestType_bit.direction;
	if (stage == CONTROL_STAGE_SETUP && direction == TUSB_DIR_IN) {
		return vendor_setup_in(rhport, req);
	} else if (stage == CONTROL_STAGE_SETUP && direction == TUSB_DIR_OUT) {
		return vendor_setup_out(rhport, req);
	} else if (stage == CONTROL_STAGE_DATA && direction == TUSB_DIR_OUT) {
		return vendor_data_out(rhport, req);
	}

	return true;
}

static inline bool vendor_setup_in(uint8_t rhport, const tusb_control_request_t *req) {
	switch ((pn_vendor_req_t)req->bRequest) {
		case REQ_GET_ERROR:
			goto send_err;

		case REQ_MODE_LIST:
			// TODO
			return false;

		case REQ_MODE_CONFIG:
			if (!pn.mode)
				goto send_bad_mode;
			data.buf[0] = pn.mode->index;
			memcpy(&data.buf[1], pn.mode->config, pn.mode->config_len);
			data.err = PN_ERR_OK;
			data.len = 1 + pn.mode->config_len;
			goto send_data_or_err;

		case REQ_GET_NAME:
			if (!pn.mode)
				goto send_bad_mode;
			data.err = pn.mode->ops.get_name(&data.buf[0], &data.buf[8], &data.buf[8 + 16]);
			data.len = 8 + 16 + 4;
			goto send_data_or_err;

		case REQ_GET_CAPACITY:
			if (!pn.mode)
				goto send_bad_mode;
			data.err = pn.mode->ops.get_capacity((uint32_t *)&data.buf[0], (uint16_t *)&data.buf[4]);
			data.len = 4 + 2;
			goto send_data_or_err;

		case REQ_GET_INFO:
			if (!pn.mode)
				goto send_bad_mode;
			data.len = sizeof(data.buf);
			data.err = pn.mode->ops.get_info(
				/* info= */ req->wValue & 0xFFFF,
				/* cached= */ req->wValue & 0x80000000,
				/* buf= */ data.buf,
				/* len= */ &data.len
			);
			goto send_data_or_err;

		case REQ_WRITE_ENABLE:
			data.err	= PN_ERR_OK;
			data.len	= sizeof(pn.write_enable);
			data.buf[0] = pn.write_enable;
			goto send_data_or_err;

		case REQ_ALLOW_MOUNT:
			data.err	= PN_ERR_OK;
			data.len	= sizeof(pn.allow_mount);
			data.buf[0] = pn.allow_mount;
			goto send_data_or_err;

		default:
			return false;
	}

send_bad_mode:
	data.err = PN_ERR_BAD_MODE;
	goto send_err;

send_data_or_err:
	if (data.err == PN_ERR_OK) {
		uint16_t xfer_len = sizeof(data.err) + data.len;
		// at most req->wLength
		xfer_len = tu_min16(xfer_len, req->wLength);
		// at least sizeof(data.err)
		xfer_len = tu_max16(xfer_len, sizeof(data.err));
		return tud_control_xfer(rhport, req, &data, xfer_len);
	}

send_err:
	return tud_control_xfer(rhport, req, &data.err, sizeof(data.err));
}

static inline bool vendor_setup_out(uint8_t rhport, const tusb_control_request_t *req) {
	data.err = PN_ERR_OK;

	switch ((pn_vendor_req_t)req->bRequest) {
		case REQ_RESET_BOOTSEL:
			rom_reset_usb_boot_extra(-1, (req->wValue & 0x7f), false);
			return false;

		case REQ_MODE_CONFIG:
			if (req->wLength > sizeof(data.buf))
				return false;
			return tud_control_xfer(rhport, req, data.buf, req->wLength);

		case REQ_WRITE_ENABLE:
			pn.write_enable = req->wValue;
			return tud_control_status(rhport, req);

		case REQ_ALLOW_MOUNT:
			pn.allow_mount = req->wValue;
			return tud_control_status(rhport, req);

		default:
			return false;
	}
}

static inline bool vendor_data_out(uint8_t rhport, const tusb_control_request_t *req) {
	switch ((pn_vendor_req_t)req->bRequest) {
		case REQ_MODE_CONFIG:
			if (req->wLength < 1)
				return true;
			hexdump(data.buf, req->wLength);
			data.err = pn_mode_config(data.buf[0], &data.buf[1], req->wLength - 1);
			return true;

		default:
			return true;
	}
}
