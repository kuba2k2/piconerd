// Copyright (c) Kuba Szczodrzyński 2026-7-9.

#pragma once

#include <piconerd.h>

#include <bsp/board.h>
#include <pico/usb_reset_interface.h>
#include <tusb.h>

// pn_ctrl_tusb.c
void pn_ctrl_tusb_init();
void pn_ctrl_tusb_loop();
