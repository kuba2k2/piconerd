file(GLOB SRCS *.c)

add_library(${PROJECT_NAME}-ctrl-ft-fsi INTERFACE)
target_sources(${PROJECT_NAME}-ctrl-ft-fsi INTERFACE ${SRCS})
target_include_directories(${PROJECT_NAME}-ctrl-ft-fsi INTERFACE ${CMAKE_CURRENT_LIST_DIR})
target_compile_definitions(${PROJECT_NAME}-ctrl-ft-fsi INTERFACE PN_CTRL_FT_FSI=1)
target_link_libraries(
	${PROJECT_NAME}-ctrl-ft-fsi
	INTERFACE
	${PROJECT_NAME}-lib
	hardware_pio
	hardware_dma
)

pico_generate_pio_header(${PROJECT_NAME}-ctrl-ft-fsi ${CMAKE_CURRENT_LIST_DIR}/ft_fsi.pio)
