add_library(PWM STATIC
    src/PWM.cpp
)

target_include_directories(PWM PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/src
)

target_link_libraries(PWM
    pico_stdlib
    hardware_pwm
)

add_library(${PROJECT_NAME}::PWM ALIAS PWM)
