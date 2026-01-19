add_library(Acionador STATIC
    src/Acionador.cpp
)

target_include_directories(Acionador PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/src
)

target_link_libraries(Acionador
    pico_stdlib
)

add_library(${PROJECT_NAME}::Acionador ALIAS Acionador)
