// Copyright (c) Kuba Szczodrzyński 2026-6-19.

#include "pn_ctrl_tusb.h"

enum {
	STRID_LANGID = 0,
	STRID_MANUFACTURER,
	STRID_PRODUCT,
	STRID_SERIAL,
	STRID_EP_VENDOR,
	STRID_EP_CDC,
	STRID_EP_MSC,
	STRID_TOTAL,
};

enum {
	ITF_CDC = 0,
	ITF_CDC_DATA,
	ITF_VENDOR,
	ITF_MSC,
	ITF_TOTAL,
};

enum {
	EP_CDC_NOTIF  = 0x81,
	EP_CDC_OUT	  = 0x02,
	EP_CDC_IN	  = 0x82,
	EP_VENDOR_OUT = 0x03,
	EP_VENDOR_IN  = 0x83,
	EP_MSC_OUT	  = 0x04,
	EP_MSC_IN	  = 0x84,
};

static const tusb_desc_device_t desc_device = {
	.bLength			= sizeof(tusb_desc_device_t),
	.bDescriptorType	= TUSB_DESC_DEVICE,
	.bcdUSB				= 0x0200,
	.bDeviceClass		= TUSB_CLASS_MISC,
	.bDeviceSubClass	= MISC_SUBCLASS_COMMON,
	.bDeviceProtocol	= MISC_PROTOCOL_IAD,
	.bMaxPacketSize0	= CFG_TUD_ENDPOINT0_SIZE,
	.idVendor			= 0x2E8A,
	.idProduct			= 0x000A,
	.bcdDevice			= 0x0101,
	.iManufacturer		= STRID_MANUFACTURER,
	.iProduct			= STRID_PRODUCT,
	.iSerialNumber		= STRID_SERIAL,
	.bNumConfigurations = 1,
};

#define CONFIG_TOTAL_LEN (TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN + TUD_VENDOR_DESC_LEN + TUD_MSC_DESC_LEN)

// Define a Vendor Class interface with a Pi Pico-compatible reset subclass/protocol
// clang-format off
// Interface number, string index, EP Out & IN address, EP size
#define TUD_VENDOR_RESET_DESCRIPTOR(_itfnum, _stridx, _epout, _epin, _epsize, _subclass, _proto)   \
	/* Interface */                                                                                \
	9, TUSB_DESC_INTERFACE, _itfnum, 0, 2, TUSB_CLASS_VENDOR_SPECIFIC, _subclass, _proto, _stridx, \
	/* Endpoint Out */                                                                             \
	7, TUSB_DESC_ENDPOINT, _epout, TUSB_XFER_BULK, U16_TO_U8S_LE(_epsize), 0,                      \
	/* Endpoint In */                                                                              \
	7, TUSB_DESC_ENDPOINT, _epin, TUSB_XFER_BULK, U16_TO_U8S_LE(_epsize), 0
// clang-format on

static const uint8_t desc_configuration[] = {
	// Config number, interface count, string index, total length, attribute, power in mA
	TUD_CONFIG_DESCRIPTOR(1, ITF_TOTAL, 0, CONFIG_TOTAL_LEN, 0x00, 100),
	// Interface number, string index, EP notification address and size, EP data address (out, in) and size.
	TUD_CDC_DESCRIPTOR(ITF_CDC, STRID_EP_CDC, EP_CDC_NOTIF, 8, EP_CDC_OUT, EP_CDC_IN, 64),
	// Interface number, string index, EP Out & IN address, EP size
	TUD_VENDOR_RESET_DESCRIPTOR(
		ITF_VENDOR,
		STRID_EP_VENDOR,
		EP_VENDOR_OUT,
		EP_VENDOR_IN,
		64,
		RESET_INTERFACE_SUBCLASS,
		RESET_INTERFACE_PROTOCOL
	),
	// Interface number, string index, EP Out & EP In address, EP size
	TUD_MSC_DESCRIPTOR(ITF_MSC, STRID_EP_MSC, EP_MSC_OUT, EP_MSC_IN, 64),
};

static const uint8_t desc_lang[4] = {sizeof(desc_lang), TUSB_DESC_STRING, 0x09, 0x04};

#define STRING_MAX_LENGTH 32
static const char *desc_string[] = {
	[STRID_MANUFACTURER] = "kuba2k2",
	[STRID_PRODUCT]		 = "PicoNERD",
	[STRID_SERIAL]		 = NULL,
	[STRID_EP_VENDOR]	 = "PicoNERD Vendor",
	[STRID_EP_CDC]		 = "PicoNERD CDC",
	[STRID_EP_MSC]		 = "PicoNERD MSC",
};
static uint16_t desc_string_buf[STRING_MAX_LENGTH + 1];

const uint8_t *tud_descriptor_device_cb(void) {
	return (const uint8_t *)&desc_device;
}

const uint8_t *tud_descriptor_configuration_cb(uint8_t index) {
	return desc_configuration;
}

const uint16_t *tud_descriptor_string_cb(uint8_t index, uint16_t langid) {
	if (index == STRID_LANGID)
		return (const uint16_t *)desc_lang;

	size_t chars;
	if (index == STRID_SERIAL) {
		chars = board_usb_get_serial(&desc_string_buf[1], 32);
	} else if (index >= STRID_TOTAL) {
		return NULL;
	} else {
		const char *str = desc_string[index];

		chars = tu_min32(strlen(str), STRING_MAX_LENGTH);
		for (size_t i = 0; i < chars; i++) {
			desc_string_buf[1 + i] = str[i];
		}
	}

	desc_string_buf[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2 * chars + 2));
	return desc_string_buf;
}
