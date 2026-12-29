add_library(rnh_core STATIC
    src/endereco.cpp
    src/normalizador_de_rua.cpp
    src/rnh_abi.cpp)

add_library(rnh::core ALIAS rnh_core)

target_include_directories(rnh_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>)

target_compile_features(rnh_core PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(rnh_core PRIVATE /W4 /permissive- /utf-8)
    if(RNH_WARNINGS_AS_ERRORS)
        target_compile_options(rnh_core PRIVATE /WX)
    endif()
else()
    target_compile_options(rnh_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    if(RNH_WARNINGS_AS_ERRORS)
        target_compile_options(rnh_core PRIVATE -Werror)
    endif()
endif()
