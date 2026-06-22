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
	spiutil
	lt_logger
)
target_include_directories(sdlib PUBLIC .)
