cmake_minimum_required(VERSION 3.16)
project(crypto_exchange_client)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Tell CMake where Homebrew installed Boost
list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew/opt/boost")

# Force classic detection logic
set(Boost_NO_BOOST_CMAKE ON)

# Only list components that actually have binaries
find_package(Boost 1.89.0 REQUIRED COMPONENTS filesystem)

find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)
find_package(absl CONFIG REQUIRED)
find_package(Protobuf REQUIRED)

file(GLOB MEXC_PROTO_FILES "${CMAKE_CURRENT_SOURCE_DIR}/proto/mexc/*.proto")

protobuf_generate_cpp(MEXC_PROTO_SRCS MEXC_PROTO_HDRS ${MEXC_PROTO_FILES})

add_library(mexc_proto ${MEXC_PROTO_SRCS} ${MEXC_PROTO_HDRS})
target_link_libraries(mexc_proto PUBLIC protobuf::libprotobuf)
target_include_directories(
        mexc_proto
        PUBLIC
        ${Protobuf_INCLUDE_DIRS}
        ${CMAKE_CURRENT_LIST_DIR}/proto
        ${CMAKE_CURRENT_BINARY_DIR}
)

add_executable(
        crypto_exchange_client
        main.cpp
        mexc_client.cpp
        mexc_client.h
)

target_include_directories(crypto_exchange_client PRIVATE ${Boost_INCLUDE_DIRS})

target_include_directories(
        crypto_exchange_client PRIVATE
        /opt/homebrew/opt/boost/include
        ${Boost_INCLUDE_DIRS}
        ${OPENSSL_INCLUDE_DIR}
)

target_link_libraries(crypto_exchange_client PRIVATE mexc_proto)

target_link_libraries(
        crypto_exchange_client
        PRIVATE
        ${Boost_LIBRARIES}
        OpenSSL::SSL
        OpenSSL::Crypto
        Threads::Threads
        protobuf::libprotobuf
        absl::log_internal_message
        absl::log_internal_check_op
        absl::raw_logging_internal
        absl::strings
)
