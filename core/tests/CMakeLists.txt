include(FetchContent)

# Catch2 é ferramenta de desenvolvimento e não entra no produto.
# Versão e hash fixados conforme docs/versoes.md.
FetchContent_Declare(Catch2
    URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.16.1.tar.gz
    URL_HASH SHA256=d16bd1b8b2364918bd472cb216394acb93bde6784890df0d91bccfb3f28d777d)
FetchContent_MakeAvailable(Catch2)

add_executable(rnh_core_tests
    test_endereco.cpp
    test_normalizador_de_rua.cpp
    test_rnh_abi.cpp
    test_captura.cpp
    test_sincronizacao.cpp)

target_link_libraries(rnh_core_tests
    PRIVATE
        rnh::core
        Catch2::Catch2WithMain)

if(MSVC)
    target_compile_options(rnh_core_tests PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(rnh_core_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(Catch)
# Descobrir testes executa o binário: em compilação cruzada (Android)
# ele não roda no host, então a descoberta só vale fora dela.
if(NOT ANDROID)
    catch_discover_tests(rnh_core_tests)
endif()

if(RNH_COM_SQLCIPHER)
    find_package(Threads REQUIRED)

    add_executable(rnh_sqlcipher_tests test_sqlcipher.cpp)
    target_link_libraries(rnh_sqlcipher_tests
        PRIVATE
            rnh_sqlcipher_lib
            rnh_crypto_lib
            Catch2::Catch2WithMain
            ${CMAKE_DL_LIBS}
            Threads::Threads)
    if(ANDROID)
        # SQLCipher loga via __android_log_print no Android.
        target_link_libraries(rnh_sqlcipher_tests PRIVATE log)
    endif()
    add_test(NAME sqlcipher_prova COMMAND rnh_sqlcipher_tests)

    add_executable(rnh_tls_tests test_canal_tls.cpp)
    target_link_libraries(rnh_tls_tests
        PRIVATE
            rnh::core
            Catch2::Catch2WithMain
            ${CMAKE_DL_LIBS}
            Threads::Threads)
    add_test(NAME tls_prova COMMAND rnh_tls_tests)

    add_executable(rnh_cofre_tests test_cofre.cpp test_repositorio_sqlcipher.cpp test_copia.cpp)
    target_link_libraries(rnh_cofre_tests
        PRIVATE
            rnh::core
            Catch2::Catch2WithMain
            ${CMAKE_DL_LIBS}
            Threads::Threads
    )
    add_test(NAME cofre_prova COMMAND rnh_cofre_tests)
endif()
