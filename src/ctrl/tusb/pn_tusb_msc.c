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
	if (tud_msc_test_unit_ready_cb(lun) && pn.mode->ops.get_name(vendor_id, product_id, product_rev) == PN_ERR_OK)
		// OK
		return;
	strncpy((char *)vendor_id, "kuba2k2", 8);
	strncpy((char *)product_id, "PicoNERD", 16);
	strncpy((char *)product_rev, "1.0", 4);
}

void tud_msc_capacity_cb(uint8_t lun, uint32_t *block_count, uint16_t *block_size) {
	if (tud_msc_test_unit_ready_cb(lun) && pn.mode->ops.get_capacity(block_count, block_size) == PN_ERR_OK)
		// OK
		return;
	*block_count = 0;
	*block_size	 = 0;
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

int32_t tud_msc_read10_cb(uint8_t lun, uint32_t lba, uint32_t offset, void *buffer, uint32_t bufsize) {
	if (!tud_msc_test_unit_ready_cb(lun))
		return -1;

	uint32_t block_count;
	uint16_t block_size;
	if (pn.mode->ops.get_capacity(&block_count, &block_size) != PN_ERR_OK)
		return -1;
	uint64_t addr = (uint64_t)lba * block_size;

	return pn.mode->ops.read(addr, buffer, bufsize) == PN_ERR_OK ? (int32_t)bufsize : -1;
}

int32_t tud_msc_write10_cb(uint8_t lun, uint32_t lba, uint32_t offset, uint8_t *buffer, uint32_t bufsize) {
	if (!tud_msc_test_unit_ready_cb(lun))
		return -1;
	if (!pn.write_enable)
		return -1;

	uint32_t block_count;
	uint16_t block_size;
	if (pn.mode->ops.get_capacity(&block_count, &block_size) != PN_ERR_OK)
		return -1;
	uint64_t addr = (uint64_t)lba * block_size;

	return pn.mode->ops.write(addr, buffer, bufsize) == PN_ERR_OK ? (int32_t)bufsize : -1;
}
