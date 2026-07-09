file(GLOB SRCS *.c)

add_library(${PROJECT_NAME}-ctrl-tusb STATIC ${SRCS})
target_include_directories(${PROJECT_NAME}-ctrl-tusb PUBLIC ${CMAKE_CURRENT_LIST_DIR})
target_compile_definitions(${PROJECT_NAME}-ctrl-tusb PUBLIC PN_CTRL_TUSB=1)
target_compile_definitions(${PROJECT_NAME}-ctrl-tusb PRIVATE PN_IN_MODULE=1)
target_link_libraries(
	${PROJECT_NAME}-ctrl-tusb
	PRIVATE
	${PROJECT_NAME}-lib
	pico_usb_reset_interface_headers
	tinyusb_additions
	tinyusb_board
	tinyusb_device
)
