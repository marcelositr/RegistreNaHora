cmake_minimum_required(VERSION 3.25)

project(RegistreNaHora
    VERSION 0.1.0
    DESCRIPTION "Registre na Hora (RNH)"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(RNH_BUILD_TESTS "Build RNH tests" ON)
option(RNH_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)
option(RNH_COM_SQLCIPHER "Compila SQLCipher e OpenSSL do fonte (prova do marco 0)" OFF)

add_subdirectory(core)

if(RNH_BUILD_TESTS)
    enable_testing()
    add_subdirectory(core/tests)
endif()
