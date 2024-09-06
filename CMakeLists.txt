cmake_minimum_required(VERSION 3.20)
project(ENCODE)

set(CMAKE_EXPORT_COMPILE_COMMANDS On)

set(CMAKE_CXX_STANDARD 20)
add_compile_options(-std=c++20 -O3)

add_executable(encode main.cpp
        HitMapGenerator.hpp
        Bitstream.hpp
        Encoder.hpp
        MemoryWrapper.hpp)

add_executable(test_encodeLUT tests/test_encodeLUT.cpp BinaryTree.hpp)
include_directories(.)
