cmake_minimum_required(VERSION 3.13)

add_library(MemoriaEepromVirtual
    src/MemoriaEepromVirtual.cpp
)

target_include_directories(MemoriaEepromVirtual PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/src
)

target_link_libraries(MemoriaEepromVirtual PUBLIC
    pico_stdlib
    hardware_flash
    hardware_sync
)
