add_library(
	spiutil
	spiutil_pico.c
)
target_link_libraries(
	spiutil
	PRIVATE
	pico_time_headers
	pico_stdlib
	hardware_spi
	hardware_dma
)
target_include_directories(spiutil PUBLIC .)
