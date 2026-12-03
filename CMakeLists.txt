cmake_minimum_required(VERSION 3.16)

project(w3_protocol_training LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# W3 Protocol Library
add_library(protocol
    src/protocol.cpp
)

target_include_directories(protocol
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# W3 Protocol Test
add_executable(test_protocol
    src/test_protocol.cpp
)

target_link_libraries(test_protocol
    PRIVATE
    protocol
)