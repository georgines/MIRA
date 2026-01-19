add_library(MineBash
        src/MineBash.cpp
)

target_include_directories(MineBash PUBLIC
        ${CMAKE_CURRENT_LIST_DIR}/src
)

target_link_libraries(MineBash PUBLIC
        pico_stdlib
        CartaoSD
)
