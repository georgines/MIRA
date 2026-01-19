add_library(AT24C32
    src/AT24C32.cpp
)

target_include_directories(AT24C32 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(AT24C32
    pico_stdlib
    hardware_i2c
)
