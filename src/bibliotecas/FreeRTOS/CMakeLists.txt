cmake_minimum_required(VERSION 3.13)

add_library(freertos_config INTERFACE)

target_include_directories(freertos_config	SYSTEM	INTERFACE
		${CMAKE_CURRENT_LIST_DIR}/src
)

set(FREERTOS_KERNEL_PATH ${CMAKE_CURRENT_LIST_DIR}/src/freertos CACHE PATH "Diretorio base do FreeRTOS" FORCE)
set(FREERTOS_CONFIG_FILE_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/src CACHE PATH "Diretorio do FreeRTOSConfig.h" FORCE)
set(FREERTOS_PORT GCC_RP2040 CACHE STRING "Porta do FreeRTOS" FORCE)
set(FREERTOS_HEAP 4 CACHE STRING "Implementacao de heap do FreeRTOS" FORCE)
set_property(CACHE FREERTOS_HEAP PROPERTY STRINGS 1 2 3 4 5)

include(${CMAKE_CURRENT_LIST_DIR}/src/freertos/portable/ThirdParty/GCC/RP2040/FreeRTOS_Kernel_import.cmake)

add_library(FreeRTOS INTERFACE)

target_link_libraries(FreeRTOS INTERFACE
		freertos_config
		FreeRTOS-Kernel
		FreeRTOS-Kernel-Heap4
)

target_include_directories(FreeRTOS	INTERFACE
		${CMAKE_CURRENT_LIST_DIR}/src
)

target_compile_definitions(FreeRTOS INTERFACE
		HABILITAR_FREERTOS=1
)
