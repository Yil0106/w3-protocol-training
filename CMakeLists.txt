cmake_minimum_required(VERSION 3.16)

project(hello_cxx LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(hello_cxx src/hello_cxx.cpp)
