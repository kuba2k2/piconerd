add_library(
	sdlib
	sdlib.c
	sdlib_debug.c
	sdlib_spi.c
)
target_link_libraries(
	sdlib
	PUBLIC
	pico_time_headers
	pico_stdlib
	hardware_spi
	hardware_dma
	lt_logger
)
target_include_directories(sdlib PUBLIC .)
