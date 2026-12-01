# message(${CMAKE_SOURCE_DIR})
# message(${CMAKE_BINARY_DIR})
# message(${CMAKE_CURRENT_SOURCE_DIR})
# message(${CMAKE_CURRENT_BINARY_DIR})
# message(${CMAKE_CURRENT_LIST_DIR})
# message(${CMAKE_CURRENT_LIST_FILE})
# message(${CMAKE_CURRENT_LIST_LINE})
# message(${CMAKE_INSTALL_PREFIX})
# message(${CMAKE_PREFIX_PATH})

# https://github.com/protocolbuffers/protobuf/blob/main/docs/cmake_protobuf_generate.md

# done at root level
# find_package(protobuf CONFIG REQUIRED)
# find_package(gRPC CONFIG REQUIRED)

# file(GLOB_RECURSE PROTOS "${CMAKE_CURRENT_LIST_DIR}/api/v1/sat.proto")

set(PROTO_ROOT "${CMAKE_SOURCE_DIR}/src/proto")
set(PROTO_OUT_DIR "${CMAKE_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${PROTO_OUT_DIR}")

# add_library(proto-objects OBJECT "${CMAKE_CURRENT_LIST_DIR}/api/v1/sat.proto")
# add_library(proto-objects STATIC)
add_library(proto-objects STATIC
    "${PROTO_ROOT}/api/v5/sat.proto"
)

target_link_libraries(proto-objects
    PUBLIC
        protobuf::libprotobuf
        protobuf::libprotoc
        gRPC::grpc++
)

# target_include_directories(proto-objects PUBLIC "$<BUILD_INTERFACE:${PROTO_OUT_DIR}>")
target_include_directories(proto-objects
    PUBLIC
        "${PROTO_OUT_DIR}"
)

# message(${PROTO_OUT_DIR})
# message(${PROTO_ROOT})

# print_common_cmake_vars()

protobuf_generate(
    TARGET proto-objects
    LANGUAGE cpp
    # PROTOS ${PROTOS}
    IMPORT_DIRS ${PROTO_ROOT}
    PROTOC_OUT_DIR "${PROTO_OUT_DIR}"
)

protobuf_generate(
    TARGET proto-objects
    LANGUAGE grpc
    # PROTOS ${PROTOS}
    GENERATE_EXTENSIONS .grpc.pb.h .grpc.pb.cc
    PLUGIN "protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>"
    IMPORT_DIRS ${PROTO_ROOT}
    PROTOC_OUT_DIR "${PROTO_OUT_DIR}"
)
