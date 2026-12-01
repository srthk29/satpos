include(FindProtobuf)
# find_package(Protobuf CONFIG REQUIRED)

# Ubuntu
# find_package(Protobuf REQUIRED)

message(STATUS "Protobuf found: ${Protobuf_FOUND}")
message(STATUS "Protobuf version: ${Protobuf_VERSION}")
message(STATUS "Protobuf include dirs: ${Protobuf_INCLUDE_DIRS}")
message(STATUS "Protobuf libraries: ${Protobuf_LIBRARIES}")
message(STATUS "Protobuf protoc libraries: ${Protobuf_PROTOC_LIBRARIES}")
