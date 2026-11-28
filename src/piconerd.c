// Copyright (c) Kuba Szczodrzyński 2026-6-19.

#include "piconerd.h"

#if PN_CTRL_FT_FSI
#include <pn_ctrl_ft_fsi.h>
#endif
#if PN_CTRL_TUSB
#include <pn_ctrl_tusb.h>
#endif

piconerd_t pn = {};

extern pn_mode_t mode_spi_nor;
extern pn_mode_t mode_sd_mmc;
extern pn_mode_t mode_nand;

int main(void) {
	set_sys_clock_khz(200000, true);
	stdio_init_all();

#if PN_CTRL_FT_FSI
	pn_ctrl_ft_fsi_init();
#endif
#if PN_CTRL_TUSB
	pn_ctrl_tusb_init();
#endif

	LT_I("PicoNERD initializing");
	LL_APPEND(pn.modes, &mode_spi_nor);
	LL_APPEND(pn.modes, &mode_sd_mmc);
	LL_APPEND(pn.modes, &mode_nand);

	int index		= 1;
	pn_mode_t *mode = NULL;
	LL_FOREACH(pn.modes, mode) {
		mode->index = index++;
		LT_I(" - mode %d: '%s'", mode->index, mode->name);
	}

	while (1) {
#if PN_CTRL_FT_FSI
		pn_ctrl_ft_fsi_loop();
#endif
#if PN_CTRL_TUSB
		pn_ctrl_tusb_loop();
#endif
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

pn_err_t pn_mode_benchmark(pn_packet_t *pkt) {
	pn_err_t err = PN_ERR_OK;
	if (!pn.mode)
		return PN_ERR_BAD_MODE;

	uint32_t block_count = pn.mode->device->block_count;
	uint16_t block_size	 = pn.mode->device->block_size;

	uint32_t start_block  = pkt->benchmark.start_block;
	uint32_t chunk_blocks = pkt->benchmark.chunk_blocks;
	uint32_t timeout_ms	  = pkt->benchmark.timeout_ms;

	uint8_t *buf = malloc(chunk_blocks * block_size);
	if (!buf)
		return PN_ERR_FAILED;

	uint32_t total_bytes  = 0;
	absolute_time_t start = get_absolute_time();
	for (uint32_t block = start_block; block < block_count; block += chunk_blocks) {
		uint64_t addr = (uint64_t)block * block_size;
		if ((err = pn.mode->ops.read(addr, buf, chunk_blocks * block_size)))
			goto out;
		total_bytes += chunk_blocks * block_size;
		if (absolute_time_diff_us(start, get_absolute_time()) > timeout_ms * 1000)
			break;
	}
	absolute_time_t end = get_absolute_time();

	pkt->benchmark.total_bytes = total_bytes;
	pkt->benchmark.total_usec  = absolute_time_diff_us(start, end);

out:
	free(buf);
	return err;
}
