// Copyright (c) Kuba Szczodrzyński 2026-6-19.

#include "pn_ctrl_tusb.h"

uint8_t tud_msc_get_maxlun_cb(void) {
	return 1;
}

bool tud_msc_test_unit_ready_cb(uint8_t lun) {
	if (pn.mode == NULL || !pn.allow_mount)
		return false;
	return true;
}

void tud_msc_inquiry_cb(uint8_t lun, uint8_t vendor_id[8], uint8_t product_id[16], uint8_t product_rev[4]) {
	if (tud_msc_test_unit_ready_cb(lun)) {
		strncpy((char *)vendor_id, pn.mode->device->vendor, 8);
		strncpy((char *)product_id, pn.mode->device->product, 16);
	} else {
		strncpy((char *)vendor_id, "kuba2k2", 8);
		strncpy((char *)product_id, "PicoNERD", 16);
	}
	strncpy((char *)product_rev, "1.0", 4);
}

void tud_msc_capacity_cb(uint8_t lun, uint32_t *block_count, uint16_t *block_size) {
	if (tud_msc_test_unit_ready_cb(lun)) {
		*block_count = pn.mode->device->block_count;
		*block_size	 = round_up_2pow(pn.mode->device->block_size);
	} else {
		*block_count = 0;
		*block_size	 = 0;
	}
}

bool tud_msc_start_stop_cb(uint8_t lun, uint8_t power_condition, bool start, bool load_eject) {
	if (!start && load_eject)
		pn.allow_mount = false;
	return tud_msc_test_unit_ready_cb(lun);
}

bool tud_msc_is_writable_cb(uint8_t lun) {
	if (!tud_msc_test_unit_ready_cb(lun))
		return false;
	return pn.write_enable;
}

int32_t tud_msc_scsi_cb(uint8_t lun, const uint8_t scsi_cmd[16], void *buffer, uint16_t bufsize) {
	tud_msc_set_sense(lun, SCSI_SENSE_ILLEGAL_REQUEST, 0x20, 0x00);
	return -1;
}

static int32_t do_read_write(
	uint32_t lba,
	uint32_t offset,
	uint8_t *buffer,
	uint32_t bufsize,
	pn_err_t (*op)(uint64_t, void *, uint32_t)
) {
	uint16_t dev_block_size = pn.mode->device->block_size;
	uint16_t msc_block_size = tu_is_power_of_two(dev_block_size) //
								  ? dev_block_size
								  : round_up_2pow(dev_block_size);

	if (offset != 0 || bufsize % msc_block_size)
		// non-block-aligned access is not supported
		return -1;
	if (bufsize == 0)
		return 0;

	uint64_t addr = (uint64_t)lba * dev_block_size;

	if (dev_block_size == msc_block_size) {
		// block_size is 2^n, can read/write directly
		return op(addr, buffer, bufsize) == PN_ERR_OK ? (int32_t)bufsize : -1;
	}

	// unaligned block_size, process part of each block
	int32_t dev_pos = 0, msc_pos = 0;
	while (msc_pos < bufsize) {
		// read/write only 'dev_block_size' of each processed block
		if (op(addr + dev_pos, buffer + msc_pos, dev_block_size) != PN_ERR_OK)
			return -1;
		// advance device and msc positions
		dev_pos += dev_block_size;
		msc_pos += msc_block_size;
	}
	return msc_pos;
}

int32_t tud_msc_read10_cb(uint8_t lun, uint32_t lba, uint32_t offset, void *buffer, uint32_t bufsize) {
	if (!tud_msc_test_unit_ready_cb(lun))
		return -1;
	return do_read_write(lba, offset, buffer, bufsize, pn.mode->ops.read);
}

int32_t tud_msc_write10_cb(uint8_t lun, uint32_t lba, uint32_t offset, uint8_t *buffer, uint32_t bufsize) {
	if (!tud_msc_test_unit_ready_cb(lun))
		return -1;
	if (!pn.write_enable)
		return -1;
	return do_read_write(lba, offset, buffer, bufsize, pn.mode->ops.write);
}
