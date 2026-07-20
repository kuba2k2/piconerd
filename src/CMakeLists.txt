# Create piconerd-lib for submodules to use
add_library(${PROJECT_NAME}-lib INTERFACE)
target_include_directories(${PROJECT_NAME}-lib INTERFACE include)
target_link_libraries(
	${PROJECT_NAME}-lib
	INTERFACE
	pico_stdlib
	lt_logger
	uthash
)

# Add submodules
add_subdirectory(ctrl/ft-fsi)
add_subdirectory(ctrl/tusb)
add_subdirectory(mode)

# Find main sources
file(GLOB SRCS *.c)

# Add main executable
add_executable(${PROJECT_NAME} ${SRCS})
target_link_libraries(${PROJECT_NAME} ${PROJECT_NAME}-lib)
target_link_libraries(${PROJECT_NAME} ${PROJECT_NAME}-ctrl-ft-fsi)
target_link_libraries(${PROJECT_NAME} ${PROJECT_NAME}-ctrl-tusb)
target_link_libraries(${PROJECT_NAME} ${PROJECT_NAME}-mode)

pico_add_extra_outputs(${PROJECT_NAME})
