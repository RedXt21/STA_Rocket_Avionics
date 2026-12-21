# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(3_in_1 C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Library: BMP280 driver
add_library(bmp280 STATIC
        ${CMAKE_CURRENT_LIST_DIR}/bmp280/bmp280.c
)
target_include_directories(bmp280 PUBLIC
        ${CMAKE_CURRENT_LIST_DIR}/bmp280
)
target_link_libraries(bmp280 PUBLIC
        pico_stdlib
        hardware_i2c
)

# Library: ATGM336H driver
add_library(ATGM336H STATIC
        ${CMAKE_CURRENT_LIST_DIR}/ATGM336H/ATGM336H.c
)
target_include_directories(ATGM336H PUBLIC
        ${CMAKE_CURRENT_LIST_DIR}/ATGM336H
)
target_link_libraries(ATGM336H PUBLIC
        pico_stdlib
        hardware_i2c
)

# Library: BNO055 driver
add_library(bno055 STATIC
        ${CMAKE_CURRENT_LIST_DIR}/bno055/bno055.c
)
target_include_directories(bno055 PUBLIC
        ${CMAKE_CURRENT_LIST_DIR}/bno055
)
target_link_libraries(bno055 PUBLIC
        pico_stdlib
        hardware_i2c
)

# Main executable (only one add_executable for 3_in_1)
add_executable(3_in_1 3_in_1.c)

pico_set_program_name(3_in_1 "3_in_1")
pico_set_program_version(3_in_1 "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(3_in_1 0)
pico_enable_stdio_usb(3_in_1 1)

target_include_directories(3_in_1 PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

target_link_libraries(3_in_1
        pico_stdlib
        hardware_i2c
        bno055
        bmp280
        ATGM336H
)

pico_add_extra_outputs(3_in_1)
