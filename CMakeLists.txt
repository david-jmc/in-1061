cmake_minimum_required(VERSION 3.10)
project("IN-1061" C)

set(CMAKE_C_STANDARD 99)

# Busca dependências globais
find_package(CURL REQUIRED)
find_library(CJSON_LIB cjson REQUIRED)

# Lista de dispositivos (basta adicionar o nome do arquivo aqui)
set(DEVICES 
    recife 
    jaboatao
)

# Loop para configurar todos os executáveis automaticamente
foreach(CITY ${DEVICES})
    set(EXE_NAME "device_${CITY}")
    
    add_executable(${EXE_NAME} devices/${CITY}.c)
    
    # Linka as libs para cada executável criado
    target_link_libraries(${EXE_NAME} PRIVATE 
        CURL::libcurl 
        ${CJSON_LIB}
    )
    
    # Inclui os headers (cjson costuma ficar em /usr/include/cjson ou /usr/include)
    target_include_directories(${EXE_NAME} PRIVATE /usr/include/cjson)
endforeach()