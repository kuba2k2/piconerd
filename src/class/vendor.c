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

static char *stages[] = {
	[CONTROL_STAGE_IDLE]  = "IDLE",
	[CONTROL_STAGE_SETUP] = "SETUP",
	[CONTROL_STAGE_DATA]  = "DATA",
	[CONTROL_STAGE_ACK]	  = "ACK",
};

static uint8_t req_buf[1024];
static int32_t last_err = PN_ERR_OK;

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

	if (stage == CONTROL_STAGE_SETUP) {
		if (req->wLength > sizeof(req_buf))
			return false;
		if (req->bRequest != REQ_GET_ERROR)
			last_err = PN_ERR_OK;

		switch ((pn_vendor_req_t)req->bRequest) {
			case REQ_RESET_BOOTSEL:
				rom_reset_usb_boot_extra(-1, (req->wValue & 0x7f), false);
				break;

			case REQ_GET_ERROR:
				if (req->bmRequestType_bit.direction == TUSB_DIR_OUT)
					return false;
				return tud_control_xfer(rhport, req, &last_err, tu_min16(sizeof(last_err), req->wLength));

			case REQ_MODE_LIST:
				if (req->bmRequestType_bit.direction == TUSB_DIR_OUT)
					return false;
				// TODO
				break;

			case REQ_MODE_CONFIG:
				if (req->bmRequestType_bit.direction == TUSB_DIR_OUT)
					return tud_control_xfer(rhport, req, req_buf, req->wLength);
				req_buf[0] = pn.mode ? pn.mode->index : 0;
				if (!pn.mode)
					return tud_control_xfer(rhport, req, req_buf, tu_min16(1, req->wLength));
				memcpy(&req_buf[1], pn.mode->config, pn.mode->config_len);
				return tud_control_xfer(rhport, req, req_buf, tu_min16(pn.mode->config_len + 1, req->wLength));

			case REQ_GET_NAME:
				if (req->bmRequestType_bit.direction == TUSB_DIR_OUT)
					return false;
				if (pn.mode)
					last_err = pn.mode->ops.get_name(&req_buf[4], &req_buf[4 + 8], &req_buf[4 + 8 + 16]);
				else
					last_err = PN_ERR_BAD_MODE;
				memcpy(req_buf, &last_err, sizeof(last_err));
				return tud_control_xfer(rhport, req, req_buf, tu_min16(4 + 8 + 16 + 4, req->wLength));

			case REQ_GET_CAPACITY:
				if (req->bmRequestType_bit.direction == TUSB_DIR_OUT)
					return false;
				if (pn.mode)
					last_err = pn.mode->ops.get_capacity((uint32_t *)&req_buf[4], (uint16_t *)&req_buf[8]);
				else
					last_err = PN_ERR_BAD_MODE;
				memcpy(req_buf, &last_err, sizeof(last_err));
				return tud_control_xfer(rhport, req, req_buf, tu_min16(4 + 4 + 2, req->wLength));

			case REQ_GET_INFO:
				if (req->bmRequestType_bit.direction == TUSB_DIR_OUT)
					return false;
				pn_info_t info = req->wValue & 0xFFFF;
				bool cached	   = req->wValue & 0x80000000;
				uint32_t len   = sizeof(req_buf) - 4;
				if (pn.mode)
					last_err = pn.mode->ops.get_info(info, cached, &req_buf[4], &len);
				else
					last_err = PN_ERR_BAD_MODE;
				memcpy(req_buf, &last_err, sizeof(last_err));
				return tud_control_xfer(rhport, req, req_buf, tu_min16(len + 4, req->wLength));

			case REQ_WRITE_ENABLE:
				if (req->bmRequestType_bit.direction == TUSB_DIR_IN)
					return tud_control_xfer(
						rhport,
						req,
						&pn.write_enable,
						tu_min16(sizeof(pn.write_enable), req->wLength)
					);
				pn.write_enable = req->wValue;
				return tud_control_status(rhport, req);

			case REQ_ALLOW_MOUNT:
				if (req->bmRequestType_bit.direction == TUSB_DIR_IN)
					return tud_control_xfer(
						rhport,
						req,
						&pn.allow_mount,
						tu_min16(sizeof(pn.allow_mount), req->wLength)
					);
				pn.allow_mount = req->wValue;
				return tud_control_status(rhport, req);
		}

		// stall on unknown requests
		return false;
	}

	if (stage == CONTROL_STAGE_DATA) {
		switch (req->bRequest) {
			case REQ_MODE_CONFIG:
				if (req->bmRequestType_bit.direction == TUSB_DIR_IN)
					break;
				if (req->wLength < 1)
					break;
				last_err = pn_mode_config(req_buf[0], &req_buf[1], req->wLength - 1);
				break;
		}
	}

	return true;
}
