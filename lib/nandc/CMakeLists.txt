add_library(
	nandc
	nandc.c
)
target_link_libraries(
	nandc
	PUBLIC
	pico_time_headers
	hardware_pio
	hardware_dma
	lt_logger
)
target_include_directories(nandc PUBLIC .)

pico_generate_pio_header(nandc ${CMAKE_CURRENT_LIST_DIR}/nandc.pio)
