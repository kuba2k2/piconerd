file(GLOB SRCS *.c)

add_library(${PROJECT_NAME}-ctrl-tusb INTERFACE)
target_sources(${PROJECT_NAME}-ctrl-tusb INTERFACE ${SRCS})
target_include_directories(${PROJECT_NAME}-ctrl-tusb INTERFACE ${CMAKE_CURRENT_LIST_DIR})
target_compile_definitions(${PROJECT_NAME}-ctrl-tusb INTERFACE PN_CTRL_TUSB=1)
target_link_libraries(
	${PROJECT_NAME}-ctrl-tusb
	INTERFACE
	${PROJECT_NAME}-lib
	pico_usb_reset_interface_headers
	tinyusb_additions
	tinyusb_board
	tinyusb_device
)
