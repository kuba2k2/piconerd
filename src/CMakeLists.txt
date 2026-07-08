add_executable(
	${PROJECT_NAME}
	piconerd.c
	piconerd_ctrl.c
	usb_descriptors.c
	utils.c
	class/cdc.c
	class/msc.c
	class/vendor.c
	mode/spi_nor.c
	mode/spi_sd.c
)

target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(
	${PROJECT_NAME}
	pico_stdlib
	hardware_pio
	pico_usb_reset_interface_headers
	tinyusb_additions
	tinyusb_board
	tinyusb_device
	lt_logger
	uthash
	sdlib
)

pico_add_extra_outputs(${PROJECT_NAME})
