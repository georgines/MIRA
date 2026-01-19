add_library(GeradorHash STATIC
    src/GeradorHash.cpp
    src/sha256.cpp
)

target_include_directories(GeradorHash PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/src
)
