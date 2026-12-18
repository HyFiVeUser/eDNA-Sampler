cmake_minimum_required(VERSION 3.16.0)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# for esp-nimble-cpp to work with arduino component
add_compile_definitions(ARDUINO_ARCH_ESP32=1)

# for littlefs library to be included
get_filename_component(configName "${CMAKE_BINARY_DIR}" NAME)
list(APPEND EXTRA_COMPONENT_DIRS "${CMAKE_SOURCE_DIR}/.pio/libdeps/${configName}/esp_littlefs")

project(io.osbk.purple-module-fw-main)