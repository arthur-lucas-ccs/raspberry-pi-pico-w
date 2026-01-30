cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.1.0)
set(toolchainVersion 13_3_Rel1)
set(picotoolVersion 2.1.0)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# 
# Inicializando o pico_sdk
set(PICO_BOARD pico_w CACHE STRING "Board type")
include(pico_sdk_import.cmake)

project(semaforo C CXX ASM)

# Inicializar a SDK do Raspberry Pi Pico
pico_sdk_init()

# Adicionar o executável (principal)
add_executable(semaforo main.c ssd1306_i2c.c)

# Definir o nome e versão do programa
pico_set_program_name(semaforo "semaforo")
pico_set_program_version(semaforo "0.1")

# Habilitar saída via USB e desabilitar UART
pico_enable_stdio_uart(semaforo 0)
pico_enable_stdio_usb(semaforo 1)

# Linkar a biblioteca padrão
target_link_libraries(semaforo pico_stdlib)

# Adicionar o diretório atual para incluir os arquivos de cabeçalho
target_include_directories(semaforo PRIVATE ${CMAKE_CURRENT_LIST_DIR})

# Incluir qualquer biblioteca adicional (como hardware_i2c)
target_link_libraries(semaforo hardware_i2c)

# Adicionar saídas extras (para flashing, etc)
pico_add_extra_outputs(semaforo)
