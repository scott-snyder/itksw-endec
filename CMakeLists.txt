cmake_minimum_required(VERSION 3.20)
project(ENCODE)

set(CMAKE_EXPORT_COMPILE_COMMANDS On)

set(CMAKE_CXX_STANDARD 20)
add_compile_options(-std=c++20 -O3)

add_executable(ENCODE main.cpp
        HitMapGenerator.hpp
        Bitstream.hpp
        Encoder.hpp
        MemoryWrapper.hpp)
