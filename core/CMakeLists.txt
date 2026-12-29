add_library(rnh_core STATIC
    src/endereco.cpp
    src/normalizador_de_rua.cpp
    src/registro.cpp
    src/catalogo_de_tipos.cpp
    src/repositorio_em_memoria.cpp
    src/anexo.cpp
    src/compartilhar.cpp
    src/sincronizacao.cpp
    src/politica_de_bloqueio.cpp
    src/rnh_abi.cpp)

add_library(rnh::core ALIAS rnh_core)

target_include_directories(rnh_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>)

target_compile_features(rnh_core PUBLIC cxx_std_20)

# Identidade e sessão TLS só entram com o OpenSSL da matriz ligado;
# sem a opção, o core continua sem dependência de criptografia.
if(RNH_COM_SQLCIPHER)
    target_sources(rnh_core PRIVATE
        src/identidade_do_aparelho.cpp
        src/canal_tls.cpp
        src/cofre.cpp
        src/repositorio_sqlcipher.cpp
        src/copia_de_seguranca.cpp
        src/rede_local.cpp)
    target_link_libraries(rnh_core PUBLIC rnh_sqlcipher_lib rnh_ssl_lib rnh_crypto_lib)
    if(ANDROID)
        target_link_libraries(rnh_core PUBLIC log)
    endif()
endif()
set_target_properties(rnh_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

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

# Biblioteca compartilhada que a GUI Flutter carrega por FFI.
# O nome de saída é librnh.so nas três plataformas.
add_library(rnh_shared SHARED src/rnh_abi.cpp)
if(RNH_COM_SQLCIPHER)
    target_sources(rnh_shared PRIVATE src/rnh_app_abi.cpp)
endif()
add_library(rnh::shared ALIAS rnh_shared)
target_link_libraries(rnh_shared PRIVATE rnh_core)
set_target_properties(rnh_shared PROPERTIES OUTPUT_NAME rnh)
