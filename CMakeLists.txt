cmake_minimum_required(VERSION 3.20)
project(codec)

set(CMAKE_EXPORT_COMPILE_COMMANDS On)
set(CMAKE_CXX_STANDARD 20)
include(FetchContent)

FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.4.0
)

FetchContent_MakeAvailable(Catch2)

add_compile_options(-std=c++20 -O3)

add_executable(encode main.cpp
        HitMapGenerator.hpp
        Bitstream.hpp
        Encoder.hpp
        MemoryWrapper.hpp
        interfaces/Event.hpp)

add_executable(test_HitMap tests/test_HitMap.cpp)
target_link_libraries(test_HitMap PRIVATE Catch2::Catch2WithMain)
add_executable(test_encodeLUT tests/test_encodeLUT.cpp)
target_link_libraries(test_encodeLUT PRIVATE Catch2::Catch2WithMain)
include_directories(.)
include(CTest)
include(Catch)
catch_discover_tests(test_HitMap test_encodeLUT)
