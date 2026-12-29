# Dependências de criptografia compiladas do fonte: SQLCipher e
# OpenSSL, ligados estaticamente (itens 3 e 5 do marco 0).
# Versões e hashes fixados conforme docs/versoes.md. Nada de pacote
# do sistema: quem cifra tem que ser o OpenSSL 3.5.10 da matriz,
# não o que a distribuição tiver instalado.
include(ExternalProject)

set(RNH_OPENSSL_URL
    https://github.com/openssl/openssl/releases/download/openssl-3.5.10/openssl-3.5.10.tar.gz)
set(RNH_OPENSSL_SHA256
    809c73022dfbda5dc7c6c6908cb838d59cbbace61c02f4e6b5cbf0b3c456ca03)
set(RNH_SQLCIPHER_URL
    https://github.com/sqlcipher/sqlcipher/archive/refs/tags/v4.22.0.tar.gz)
set(RNH_SQLCIPHER_SHA256
    da37fa00352b7f95fbea49edbe564bceb6279ba780fe011caf6c3bf4d9807089)

set(RNH_DEPS_PREFIX ${CMAKE_BINARY_DIR}/deps)

# No Android, OpenSSL e SQLCipher compilam cruzado com o NDK para
# armeabi-v7a (aparelho de rota real: Galaxy A01, Android 12).
# ANDROID_NDK_HOME aponta para o NDK r28c instalado.
if(ANDROID)
    set(RNH_NDK_BIN $ENV{ANDROID_NDK_HOME}/toolchains/llvm/prebuilt/linux-x86_64/bin)
    set(RNH_OPENSSL_CONFIGURE
        ${CMAKE_COMMAND} -E env
        ANDROID_NDK_ROOT=$ENV{ANDROID_NDK_HOME}
        PATH=${RNH_NDK_BIN}:$ENV{PATH}
        <SOURCE_DIR>/Configure android-arm
        -D__ANDROID_API__=26
        --prefix=${RNH_DEPS_PREFIX}/openssl
        --openssldir=${RNH_DEPS_PREFIX}/openssl/ssl
        no-shared no-tests no-module)
    set(RNH_SQLCIPHER_ENV
        "CC=${RNH_NDK_BIN}/armv7a-linux-androideabi26-clang"
        "AR=${RNH_NDK_BIN}/llvm-ar"
        "RANLIB=${RNH_NDK_BIN}/llvm-ranlib"
        "LDFLAGS=${RNH_DEPS_PREFIX}/openssl/lib/libcrypto.a -ldl -lm -llog")
    set(RNH_SQLCIPHER_HOST --host=arm-linux-androideabi)
    set(RNH_CRYPTO_LIB ${RNH_DEPS_PREFIX}/openssl/lib/libcrypto.a)
    set(RNH_SSL_LIB ${RNH_DEPS_PREFIX}/openssl/lib/libssl.a)
else()
    set(RNH_NDK_BIN "")
    set(RNH_OPENSSL_CONFIGURE
        <SOURCE_DIR>/config
        --prefix=${RNH_DEPS_PREFIX}/openssl
        --openssldir=${RNH_DEPS_PREFIX}/openssl/ssl
        no-shared no-tests no-module)
    set(RNH_SQLCIPHER_ENV
        "LDFLAGS=${RNH_DEPS_PREFIX}/openssl/lib64/libcrypto.a -ldl -lpthread -lm")
    set(RNH_SQLCIPHER_HOST "")
    set(RNH_CRYPTO_LIB ${RNH_DEPS_PREFIX}/openssl/lib64/libcrypto.a)
    set(RNH_SSL_LIB ${RNH_DEPS_PREFIX}/openssl/lib64/libssl.a)
endif()

# OpenSSL estático, sem módulos e sem testes: libcrypto para o
# SQLCipher e para a identidade, libssl para a sessão TLS.
ExternalProject_Add(rnh_openssl
    URL ${RNH_OPENSSL_URL}
    URL_HASH SHA256=${RNH_OPENSSL_SHA256}
    PREFIX ${RNH_DEPS_PREFIX}/openssl-build
    CONFIGURE_COMMAND ${RNH_OPENSSL_CONFIGURE}
    BUILD_COMMAND ${CMAKE_COMMAND} -E env PATH=${RNH_NDK_BIN}:$ENV{PATH} make -j2 build_libs
    INSTALL_COMMAND ${CMAKE_COMMAND} -E env PATH=${RNH_NDK_BIN}:$ENV{PATH} make install_dev
    BUILD_BYPRODUCTS ${RNH_CRYPTO_LIB} ${RNH_SSL_LIB}
    BUILD_IN_SOURCE 1)

# Defines obrigatórios da documentação oficial do SQLCipher:
# SQLITE_HAS_CODEC, TEMP_STORE, EXTRA_INIT/SHUTDOWN e THREADSAFE.
# O EXTRA_INIT_MUTEXED é a recomendação atual contra corrida entre
# conexões simultâneas; o EXTRA_INIT continua obrigatório.
ExternalProject_Add(rnh_sqlcipher
    DEPENDS rnh_openssl
    URL ${RNH_SQLCIPHER_URL}
    URL_HASH SHA256=${RNH_SQLCIPHER_SHA256}
    PREFIX ${RNH_DEPS_PREFIX}/sqlcipher-build
    CONFIGURE_COMMAND
        ${CMAKE_COMMAND} -E env
        "CFLAGS=-DSQLITE_HAS_CODEC -DSQLITE_TEMP_STORE=2 -DSQLITE_THREADSAFE=1 -DSQLITE_EXTRA_INIT=sqlcipher_extra_init -DSQLITE_EXTRA_INIT_MUTEXED=sqlcipher_extra_init -DSQLITE_EXTRA_SHUTDOWN=sqlcipher_extra_shutdown -I${RNH_DEPS_PREFIX}/openssl/include"
        ${RNH_SQLCIPHER_ENV}
        <SOURCE_DIR>/configure
        ${RNH_SQLCIPHER_HOST}
        --prefix=${RNH_DEPS_PREFIX}/sqlcipher
        --disable-shared
        --disable-tcl
        --with-tempstore=yes
    BUILD_COMMAND make -j2
    INSTALL_COMMAND make install
    BUILD_BYPRODUCTS ${RNH_DEPS_PREFIX}/sqlcipher/lib/libsqlite3.a
    BUILD_IN_SOURCE 0)

# O CMake exige que diretório de include de alvo importado exista já
# na geração; quem preenche é o ExternalProject, durante o build.
file(MAKE_DIRECTORY ${RNH_DEPS_PREFIX}/sqlcipher/include)
file(MAKE_DIRECTORY ${RNH_DEPS_PREFIX}/openssl/include)

add_library(rnh_sqlcipher_lib STATIC IMPORTED GLOBAL)
set_target_properties(rnh_sqlcipher_lib PROPERTIES
    IMPORTED_LOCATION ${RNH_DEPS_PREFIX}/sqlcipher/lib/libsqlite3.a
    INTERFACE_INCLUDE_DIRECTORIES ${RNH_DEPS_PREFIX}/sqlcipher/include)
add_dependencies(rnh_sqlcipher_lib rnh_sqlcipher)

add_library(rnh_crypto_lib STATIC IMPORTED GLOBAL)
set_target_properties(rnh_crypto_lib PROPERTIES
    IMPORTED_LOCATION ${RNH_CRYPTO_LIB}
    INTERFACE_INCLUDE_DIRECTORIES ${RNH_DEPS_PREFIX}/openssl/include)
add_dependencies(rnh_crypto_lib rnh_openssl)

add_library(rnh_ssl_lib STATIC IMPORTED GLOBAL)
set_target_properties(rnh_ssl_lib PROPERTIES
    IMPORTED_LOCATION ${RNH_SSL_LIB}
    INTERFACE_INCLUDE_DIRECTORIES ${RNH_DEPS_PREFIX}/openssl/include)
add_dependencies(rnh_ssl_lib rnh_openssl)
