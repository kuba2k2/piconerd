// Copyright (c) Kuba Szczodrzyński 2026-7-9.

#include "pn_ctrl_ft_fsi.h"

#include <hardware/dma.h>
#include <hardware/pio.h>

#include <ft_fsi.pio.h>

#define PIN_FSDI  18
#define PIN_FSCLK 19
#define PIN_FSDO  20
#define PIN_FSCTS 21

static uint freq  = 50 * 1000 * 1000;
static PIO pio	  = pio0;
static uint sm_rx = 0;
static uint sm_tx = 1;

void pn_ctrl_ft_fsi_init() {
	// configure outputs for PIO
	pio_gpio_init(pio, PIN_FSDI);
	pio_gpio_init(pio, PIN_FSCLK);
	// configure inputs as pull-up (avoid receiving if floating)
	gpio_pull_up(PIN_FSDO);
	gpio_pull_up(PIN_FSCTS);

	// configure and start PIO state machines
	uint offs_rx = pio_add_program(pio, &ft_fsi_rx_program);
	uint offs_tx = pio_add_program(pio, &ft_fsi_tx_program);
	ft_fsi_rx_program_init(pio, sm_rx, offs_rx, PIN_FSCLK, PIN_FSDO, freq);
	ft_fsi_tx_program_init(pio, sm_tx, offs_tx, PIN_FSDI, PIN_FSCLK, PIN_FSCTS, freq);
	ft_fsi_program_start(pio, sm_rx, sm_tx);

	// receive the first packet
	ft_fsi_recv(&pn.pkt, sizeof(pn.pkt));
}

void pn_ctrl_ft_fsi_loop() {
	// check if anything was received from the PIO
	uint32_t read_len = ft_fsi_recv_len();
	if (read_len == 0)
		return;

	// process the packet
	pn_err_t err = pn_cmd_handle(&pn.pkt, read_len);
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
	ft_fsi_send(&pn.pkt, pn.pkt.hdr.len);
	// receive the next packet
	ft_fsi_recv(&pn.pkt, sizeof(pn.pkt));
}
