// Copyright (c) Kuba Szczodrzyński 2026-7-9.

#include "pn_ctrl_tusb.h"

void pn_ctrl_tusb_init() {
	board_init();
	tusb_init();
}

void pn_ctrl_tusb_loop() {
	tud_task();
}
