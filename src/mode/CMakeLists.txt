file(GLOB SRCS *.c)

add_library(${PROJECT_NAME}-mode STATIC ${SRCS})
target_include_directories(${PROJECT_NAME}-mode PRIVATE ${CMAKE_CURRENT_LIST_DIR})
target_compile_definitions(${PROJECT_NAME}-mode PUBLIC PN_MODE_ALL=1)
target_compile_definitions(${PROJECT_NAME}-mode PRIVATE PN_IN_MODULE=1)
target_link_libraries(
	${PROJECT_NAME}-mode
	PRIVATE
	${PROJECT_NAME}-lib
	sdlib
)
