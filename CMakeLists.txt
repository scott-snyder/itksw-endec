cmake_minimum_required(VERSION 3.27)
project(ENCODE)

set(CMAKE_CXX_STANDARD 20)
add_compile_options(-std=c++20 -O3)

add_executable(ENCODE main.cpp
        ItkChipTraits.hpp
        HitMapGenerator.hpp
        bitstream.hpp
        Encoder.hpp)
