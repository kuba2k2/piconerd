// Copyright (c) Kuba Szczodrzyński 2026-6-19.

#pragma once

#define CFG_TUSB_RHPORT0_MODE (OPT_MODE_DEVICE | OPT_MODE_HIGH_SPEED)

#define CFG_TUD_ENABLED 1
#define CFG_TUD_VENDOR	1
#define CFG_TUD_CDC		1
#define CFG_TUD_MSC		1

#define CFG_TUD_VENDOR_RX_BUFSIZE (0)
#define CFG_TUD_VENDOR_TX_BUFSIZE (8 + 8192) // sizeof(pn_cmd_hdr_t) + PN_CMD_DATA_SIZE
#define CFG_TUD_CDC_RX_BUFSIZE	  (64)
#define CFG_TUD_CDC_TX_BUFSIZE	  (64)
#define CFG_TUD_CDC_EP_BUFSIZE	  (64)
#define CFG_TUD_MSC_EP_BUFSIZE	  (4096)
