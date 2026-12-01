# add_subdirectory(generated)
add_subdirectory(proto)

# find_package(OpenSSL REQUIRED)

add_executable(satpos
    main.cpp
    client.h
    client.cpp
    parse.h
    parse.cpp
    orbital_elements.cpp
    parse_tle.h
    parse_tle.cpp
    server.h
    server.cpp
    utils.h
    utils.cpp
)

option(GRPC_SERVER_ENABLE_TLS "Enable TLS" ON)
option(GRPC_SERVER_ENABLE_MUTUAL_TLS "Enable mTLS" ON)
option(GRPC_SERVER_PRODUCTION "Production GRPC Server" ON)

if (GRPC_SERVER_ENABLE_TLS)
    target_compile_definitions(satpos PRIVATE GRPC_SERVER_ENABLE_TLS)
endif()

if (GRPC_SERVER_ENABLE_MUTUAL_TLS)
    target_compile_definitions(satpos PRIVATE GRPC_SERVER_ENABLE_MUTUAL_TLS)
endif()

if (GRPC_SERVER_PRODUCTION)
    target_compile_definitions(satpos PRIVATE GRPC_SERVER_PRODUCTION)
endif()

set(GRPC_SERVER_TLS_CERTS_DIRECTORY "/Users/sarthak/Documents/code/certme/certs/satpos/")

target_compile_definitions(satpos PRIVATE GRPC_SERVER_TLS_SERVER_KEY_PATH="${GRPC_SERVER_TLS_CERTS_DIRECTORY}/server.key")
target_compile_definitions(satpos PRIVATE GRPC_SERVER_TLS_SERVER_CERTIFICATE_CHAIN_PATH="${GRPC_SERVER_TLS_CERTS_DIRECTORY}/server.crt")
target_compile_definitions(satpos PRIVATE GRPC_SERVER_MUTUAL_TLS_CLIENT_ROOT_CA_PATH="${GRPC_SERVER_TLS_CERTS_DIRECTORY}/ca.crt")

# target_compile_definitions(satpos PRIVATE CPPHTTPLIB_OPENSSL_SUPPORT)

# target_include_directories(satpos PRIVATE ${PROJECT_SOURCE_DIR}/include/satpos)

target_link_libraries(satpos
    PRIVATE
    simdjson
    sgp4
    # httplib
    # benchmark
    # propsrv
    proto-objects
    # OpenSSL::SSL
    # OpenSSL::Crypto
    curlpp
)
