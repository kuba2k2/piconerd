// Copyright (c) Kuba Szczodrzyński 2026-6-19.

#include "pn_ctrl_tusb.h"

static const char *stages[] = {
	[CONTROL_STAGE_IDLE]  = "IDLE",
	[CONTROL_STAGE_SETUP] = "SETUP",
	[CONTROL_STAGE_DATA]  = "DATA",
	[CONTROL_STAGE_ACK]	  = "ACK",
};

static uint32_t pkt_pos = 0;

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

	if (stage == CONTROL_STAGE_SETUP && req->bRequest == RESET_REQUEST_BOOTSEL) {
		rom_reset_usb_boot_extra(-1, (req->wValue & 0x7f), false);
	}

	return true;
}

void tud_vendor_rx_cb(uint8_t itf, const uint8_t *buffer, uint16_t bufsize) {
	// check for overflows
	if (pkt_pos + bufsize > sizeof(pn.pkt.buf))
		goto reset;
	// copy chunk to the packet buffer
	memcpy(&pn.pkt.buf[pkt_pos], buffer, bufsize);
	pkt_pos += bufsize;

	// process the packet
	pn_err_t err = pn_cmd_handle(&pn.pkt, pkt_pos);
	if (err == PN_ERR_NO_RESPONSE)
		return;

	// fixup response magic
	pn.pkt.hdr.magic = PN_CMD_MAGIC;
	// assign error code to response
	pn.pkt.hdr.err = err;
	// clear response data in case of errors
	if (err != PN_ERR_OK)
		pn.pkt.hdr.len = sizeof(pn.pkt.hdr);

	// write response
	tud_vendor_write(&pn.pkt, pn.pkt.hdr.len);
	tud_vendor_write_flush();

reset:
	pkt_pos = 0;
}
