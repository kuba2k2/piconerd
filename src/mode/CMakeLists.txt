file(GLOB SRCS *.c)

add_library(${PROJECT_NAME}-mode INTERFACE)
target_sources(${PROJECT_NAME}-mode INTERFACE ${SRCS})
target_include_directories(${PROJECT_NAME}-mode INTERFACE ${CMAKE_CURRENT_LIST_DIR})
target_compile_definitions(${PROJECT_NAME}-mode INTERFACE PN_MODE_ALL=1)
target_link_libraries(
	${PROJECT_NAME}-mode
	INTERFACE
	${PROJECT_NAME}-lib
	sdlib
	nandc
)
