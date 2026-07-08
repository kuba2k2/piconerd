// Copyright (c) Kuba Szczodrzyński 2026-6-19.

#include "piconerd.h"

piconerd_t pn = {};

extern pn_mode_t mode_spi_nor;
extern pn_mode_t mode_spi_sd;

int main(void) {
	set_sys_clock_khz(200000, true);
	board_init();
	tusb_init();
	stdio_init_all();

	LT_I("PicoNERD initializing");
	LL_APPEND(pn.modes, &mode_spi_nor);
	LL_APPEND(pn.modes, &mode_spi_sd);

	int index		= 1;
	pn_mode_t *mode = NULL;
	LL_FOREACH(pn.modes, mode) {
		mode->index = index++;
		LT_I(" - mode %d: '%s'", mode->index, mode->name);
	}

	while (1) {
		tud_task();
	}
}

pn_err_t pn_mode_config(uint8_t index, void *config, uint32_t len) {
	// unload the previous mode, if any
	if (pn.mode != NULL)
		pn.mode->ops.unload();
	pn.mode = NULL;

	// index 0 means unload all modes
	if (index == 0)
		return PN_ERR_OK;

	// search mode by specified index
	pn_mode_t *mode = NULL;
	LL_SEARCH_SCALAR(pn.modes, mode, index, index);
	// return if not found
	if (mode == NULL)
		return PN_ERR_BAD_MODE;

	// reset previous mode configuration
	memset(mode->config, 0, mode->config_len);

	// load the new mode, assign to pn if no error
	LT_I("Loading mode '%s' at index %u, config length: %lu bytes", mode->name, index, len);
	pn_err_t err = mode->ops.load(config, len);
	pn.mode		 = err == PN_ERR_OK ? mode : NULL;
	// unload it if load failed
	if (err != PN_ERR_OK) {
		LT_E("Mode '%s' load failed; err=%s", mode->name, pn_error_str(err));
		mode->ops.unload();
	}
	return err;
}
