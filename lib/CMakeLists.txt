cmake_minimum_required(VERSION 3.20)

# lt_logger
add_subdirectory(lt_logger lt_logger)

# nandc
add_subdirectory(nandc nandc)

# spiutil
add_subdirectory(spiutil spiutil)

# sdlib
add_subdirectory(sdlib sdlib)

# uthash
add_library(uthash INTERFACE)
target_include_directories(uthash INTERFACE "uthash/src/")
