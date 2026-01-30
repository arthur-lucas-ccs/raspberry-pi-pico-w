cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Determina o diretório home do usuário (funciona em Windows e Linux)
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()

# == NÃO EDITE AS LINHAS A SEGUIR para que a extensão Raspberry Pi Pico VS Code funcione ==
set(sdkVersion 2.1.0)
set(toolchainVersion 13_3_Rel1)
set(picotoolVersion 2.1.0)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()

# Define o caminho do Pico SDK.
# Caso a variável PICO_SDK_PATH não esteja definida, assume que o SDK está em <HOME>/pico-sdk.
if (NOT DEFINED PICO_SDK_PATH)
    set(PICO_SDK_PATH ${USERHOME}/pico-sdk)
endif()

if (NOT EXISTS ${PICO_SDK_PATH})
    message(FATAL_ERROR "Pico SDK não encontrado em ${PICO_SDK_PATH}. Defina a variável PICO_SDK_PATH ou instale o Pico SDK neste local.")
endif()

include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(joystick C CXX ASM)

pico_sdk_init()

add_executable(joystick
   joystick.c
   ssd1306_i2c.c
)

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(joystick 0)
pico_enable_stdio_usb(joystick 1)

target_link_libraries(joystick pico_stdlib hardware_adc hardware_pwm hardware_i2c pico_multicore hardware_clocks)
target_include_directories(joystick PRIVATE ${CMAKE_CURRENT_LIST_DIR})

pico_add_extra_outputs(joystick)


