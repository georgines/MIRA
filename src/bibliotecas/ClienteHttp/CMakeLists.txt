add_library(ClienteHttp
    src/ClienteHttp.cpp
    src/ConexaoHttpWifi.cpp
)

target_include_directories(ClienteHttp PUBLIC
        ${CMAKE_CURRENT_LIST_DIR}/src
)

target_link_libraries(ClienteHttp PUBLIC
        pico_stdlib       
        Wifi
)

target_compile_definitions(ClienteHttp PUBLIC
        WIFI_FRAGMENTO_HTTP_CLIENTE=1
)
