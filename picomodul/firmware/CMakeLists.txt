cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD weact_studio_rp2350b_core CACHE STRING "Board")
include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(kcpico C CXX ASM)
pico_sdk_init()

include(fatfs.cmake)

# Der Lader (picomodul/lader) wird als Feld in die Firmware uebernommen.
set(LADER_ROM ${CMAKE_CURRENT_SOURCE_DIR}/../lader/build/lader.rom)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_custom_command(
    OUTPUT lader_rom.c
    COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/rom2c.py ${LADER_ROM} lader_rom.c
    DEPENDS ${LADER_ROM} rom2c.py)

add_executable(kcpico
    src/main.c src/bus.c src/cmd.c src/disk.c src/usb.c
    ${CMAKE_CURRENT_BINARY_DIR}/lader_rom.c
    ${FATFS_DIR}/ff.c ${FATFS_DIR}/ffunicode.c)

target_include_directories(kcpico PRIVATE src ${FATFS_DIR})
target_link_libraries(kcpico
    pico_stdlib pico_multicore hardware_flash hardware_watchdog tinyusb_device tinyusb_board)

pico_add_extra_outputs(kcpico)
