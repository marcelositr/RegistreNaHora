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
    test_rnh_abi.cpp)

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
catch_discover_tests(rnh_core_tests)
